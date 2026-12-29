/*
 * Copyright (C) 2026 Peter Werno
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, see
 * <https://www.gnu.org/licenses/>.
 *
 * Peter Werno <pwerno@gmx.de>
 */

package de.jamiga.ldap;

import de.jamiga.ssl.TlsSocket;
import java.io.IOException;
import java.io.InputStream;
import java.io.InterruptedIOException;
import java.io.OutputStream;
import java.net.InetSocketAddress;
import java.net.Socket;
import java.util.HashMap;
import java.util.LinkedList;
import javax.naming.CommunicationException;
import javax.naming.InterruptedNamingException;
import javax.naming.NamingException;
import javax.naming.ServiceUnavailableException;
import javax.net.SocketFactory;
import javax.net.ssl.SSLException;

/**
 * A connection to a server. Several requests can be under way at the same
 * time: each answer has the number of its request. There is no thread of its
 * own that reads (on an Amiga each costs a stack): one of those that wait
 * reads for all.
 */
final class Connection
{
  /** Larger messages must be a mistake */
  private static final int MOST = 64 * 1024 * 1024;

  /** What was asked, with the answers that nobody has fetched yet */
  static final class Request
  {
    int id;
    private final LinkedList answers = new LinkedList();
  }

  final String host;
  final int port;
  /** Uses TLS */
  boolean secure;
  /** By StartTls */
  boolean negotiated;
  /** Does this connection know who we are? See LdapCtx.connection() */
  Object login;
  /** For the controls: 2 has none */
  int version = 3;

  private final int readTimeout;
  private Socket socket;
  private InputStream in;
  private OutputStream out;
  private Socket plain;

  private byte[] data = new byte[4096];
  private int filled;

  private final HashMap requests = new HashMap();
  private int lastId;
  private boolean reading;
  private NamingException broken;
  private int users = 1;

  Connection(String host, int port, SocketFactory factory, boolean secure, boolean checkName, int connectTimeout,
             int readTimeout) throws NamingException
  {
    this.host = host;
    this.port = port;
    this.readTimeout = readTimeout;
    this.secure = secure;
    try
      {
        if (factory == null)
          {
            socket = new Socket();
            socket.connect(address(host, port), connectTimeout);
          }
        else
          {
            Socket s = null;
            if (connectTimeout > 0)
              try
                {
                  s = factory.createSocket();
                }
              catch (IOException e)
                {
                  // not every factory can do that
                }
            if (s != null)
              s.connect(address(host, port), connectTimeout);
            else
              s = factory.createSocket(host, port);
            socket = s;
          }
        socket.setTcpNoDelay(true);
        if (secure && socket instanceof TlsSocket)
          {
            TlsSocket s = (TlsSocket) socket;
            s.startHandshake();
            if (checkName && ! s.matches(host))
              throw new SSLException("The certificate of the server is not for " + host);
          }
        in = socket.getInputStream();
        out = socket.getOutputStream();
      }
    catch (IOException e)
      {
        shut();
        throw because(new CommunicationException(host + ":" + port), e);
      }
  }

  private static InetSocketAddress address(String host, int port) throws IOException
  {
    InetSocketAddress a = new InetSocketAddress(host, port);
    if (a.isUnresolved())
      throw new java.net.UnknownHostException(host);
    return a;
  }

  static NamingException because(NamingException e, Throwable cause)
  {
    e.setRootCause(cause);
    return e;
  }

  // --- who uses it ---

  synchronized Connection use()
  {
    users++;
    return this;
  }

  synchronized boolean shared()
  {
    return users > 1;
  }

  /** The last one closes the connection */
  void leave()
  {
    synchronized (this)
      {
        if (--users != 0)
          return;
      }
    try
      {
        if (broken == null)
          {
            Ber b = new Ber();
            int message = b.begin(Ber.SEQUENCE);
            b.integer(Ber.INTEGER, nextId());
            b.finish(b.begin(0x42));                    // UnbindRequest
            b.finish(message);
            write(b);
          }
      }
    catch (IOException e)
      {
      }
    fail(new CommunicationException("connection closed"));
  }

  boolean isBroken()
  {
    return broken != null;
  }

  private void fail(NamingException e)
  {
    synchronized (requests)
      {
        if (broken == null)
          broken = e;
        requests.notifyAll();
      }
    shut();
  }

  private void shut()
  {
    try
      {
        if (socket != null)
          socket.close();
        if (plain != null)
          plain.close();
      }
    catch (IOException e)
      {
      }
  }

  // --- asking ---

  private int nextId()
  {
    synchronized (requests)
      {
        lastId = lastId == Integer.MAX_VALUE ? 1 : lastId + 1;
        return lastId;
      }
  }

  private void write(Ber b) throws IOException
  {
    byte[] message = b.toByteArray();
    synchronized (this)
      {
        out.write(message);
        out.flush();
      }
  }

  /** Sends a request: "operation" is ready, the number and the controls come around it */
  Request send(byte[] operation, byte[] controls) throws NamingException
  {
    Request r = new Request();
    r.id = nextId();
    Ber b = new Ber();
    int message = b.begin(Ber.SEQUENCE);
    b.integer(Ber.INTEGER, r.id);
    b.raw(operation);
    if (controls != null && version >= 3)
      b.raw(controls);
    b.finish(message);
    synchronized (requests)
      {
        if (broken != null)
          throw brokenNow();
        requests.put(new Integer(r.id), r);
      }
    try
      {
        write(b);
      }
    catch (IOException e)
      {
        fail(because(new CommunicationException("connection closed"), e));
        throw brokenNow();
      }
    return r;
  }

  /** A new one: more than one thread may get it */
  private NamingException brokenNow()
  {
    NamingException e = broken instanceof ServiceUnavailableException
      ? (NamingException) new ServiceUnavailableException(broken.getMessage())
      : new CommunicationException(broken.getMessage());
    if (broken.getRootCause() != null)
      e.setRootCause(broken.getRootCause());
    return e;
  }

  /** No more answers are wanted */
  void forget(Request r)
  {
    synchronized (requests)
      {
        requests.remove(new Integer(r.id));
        r.answers.clear();
      }
  }

  void abandon(Request r)
  {
    forget(r);
    if (broken != null)
      return;
    Ber b = new Ber();
    int message = b.begin(Ber.SEQUENCE);
    b.integer(Ber.INTEGER, nextId());
    b.integer(0x50, r.id);                              // AbandonRequest
    b.finish(message);
    try
      {
        write(b);
      }
    catch (IOException e)
      {
        fail(because(new CommunicationException("connection closed"), e));
      }
  }

  /** The next answer to a request: the message behind its number */
  Ber answer(Request r) throws NamingException
  {
    long until = readTimeout > 0 ? System.currentTimeMillis() + readTimeout : 0;
    for (;;)
      {
        long rest = 0;
        synchronized (requests)
          {
            for (;;)
              {
                if (! r.answers.isEmpty())
                  return (Ber) r.answers.removeFirst();
                if (broken != null)
                  throw brokenNow();
                if (until != 0)
                  {
                    rest = until - System.currentTimeMillis();
                    if (rest <= 0)
                      throw new CommunicationException("LDAP response read timed out, timeout used:" + readTimeout
                                                       + "ms.");
                  }
                if (! reading)
                  break;
                try
                  {
                    requests.wait(rest);
                  }
                catch (InterruptedException e)
                  {
                    throw new InterruptedNamingException("Interrupted during LDAP operation");
                  }
              }
            reading = true;
          }
        byte[] message = null;
        NamingException problem = null;
        try
          {
            message = read((int) rest);
          }
        catch (InterruptedIOException e)
          {
            // Then the loop finds that it is too late
          }
        catch (IOException e)
          {
            problem = because(new CommunicationException("connection closed"), e);
          }
        finally
          {
            // Before the next one may read: the answers must stay in order
            if (message != null)
              problem = deliver(message);
            synchronized (requests)
              {
                reading = false;
                requests.notifyAll();
              }
          }
        if (problem != null)
          fail(problem);
      }
  }

  private NamingException deliver(byte[] message)
  {
    try
      {
        Ber b = new Ber(message, 0, message.length).open(Ber.SEQUENCE);
        int id = b.integer(Ber.INTEGER);
        if (id == 0)
          {
            // The server speaks without being asked: it says goodbye
            Answer a = new Answer(b);
            return new ServiceUnavailableException(a.message());
          }
        synchronized (requests)
          {
            Request r = (Request) requests.get(new Integer(id));
            if (r != null)
              {
                r.answers.add(b);
                requests.notifyAll();
              }
          }
        return null;
      }
    catch (IOException e)
      {
        return because(new CommunicationException("connection closed"), e);
      }
  }

  /**
   * Reads one message. After a timeout the part that is there stays for the
   * next time.
   */
  private byte[] read(int timeout) throws IOException
  {
    socket.setSoTimeout(timeout);
    for (;;)
      {
        int size = size();
        if (size > 0 && filled >= size)
          {
            byte[] message = new byte[size];
            System.arraycopy(data, 0, message, 0, size);
            filled -= size;
            System.arraycopy(data, size, data, 0, filled);
            return message;
          }
        if (size > data.length)
          {
            byte[] more = new byte[size + 1024];
            System.arraycopy(data, 0, more, 0, filled);
            data = more;
          }
        int n = in.read(data, filled, data.length - filled);
        if (n < 0)
          throw new java.io.EOFException("The server has closed the connection");
        filled += n;
      }
  }

  /** The length of the message at the front of the buffer, 0: not known yet */
  private int size() throws IOException
  {
    // The end of TLS after StartTls.close(): a record with two bytes
    while (filled > 0 && data[0] == 0x15 && ! secure)
      {
        int record = filled < 5 ? 5 : 5 + ((data[3] & 0xff) << 8 | data[4] & 0xff);
        if (filled < record)
          return 0;
        filled -= record;
        System.arraycopy(data, record, data, 0, filled);
      }
    if (filled < 2)
      return 0;
    if (data[0] != Ber.SEQUENCE)
      throw new IOException("This is not an LDAP server");
    int length = data[1];
    if (length >= 0)
      return 2 + length;
    int n = length & 0x7f;
    if (n == 0 || n > 4)
      throw new IOException("Bad answer from the LDAP server: unknown length");
    if (filled < 2 + n)
      return 0;
    length = 0;
    for (int i = 0; i < n; i++)
      length = length << 8 | data[2 + i] & 0xff;
    if (length < 0 || length > MOST)
      throw new IOException("Bad answer from the LDAP server: too long");
    return 2 + n + length;
  }

  // --- StartTls ---

  Socket socket()
  {
    return socket;
  }

  /** Goes on with TLS, or without it again (null) */
  synchronized void change(Socket tls) throws IOException
  {
    if (tls != null)
      {
        if (filled > 0)
          throw new IOException("The server sent something before TLS began");
        plain = socket;
        socket = tls;
      }
    else if (plain != null)
      {
        socket = plain;
        plain = null;
      }
    secure = negotiated = tls != null;
    in = socket.getInputStream();
    out = socket.getOutputStream();
  }
}
