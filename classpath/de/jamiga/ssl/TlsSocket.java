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

package de.jamiga.ssl;

import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.InetAddress;
import java.net.InetSocketAddress;
import java.net.Socket;
import java.net.SocketAddress;
import java.net.SocketException;
import java.nio.channels.SocketChannel;
import java.security.cert.CertificateException;
import java.util.ArrayList;
import javax.net.ssl.HandshakeCompletedEvent;
import javax.net.ssl.HandshakeCompletedListener;
import javax.net.ssl.SSLException;
import javax.net.ssl.SSLHandshakeException;
import javax.net.ssl.SSLSession;
import javax.net.ssl.SSLSocket;

/**
 * A client with TLS 1.2 or 1.3 on top of another socket. The handshake takes place
 * with the first use of a stream, or with startHandshake(). As with the JDK
 * it does not look whether the certificate is for the right server: that is
 * up to the program (matches(), https: does it).
 *
 * Locks, in this order: "handshake"; "reading" or "writing"; "engine", which
 * is held for each call of Tls, but never while waiting for the network.
 */
public final class TlsSocket extends SSLSocket
{
  private static final String[] PROTOCOLS = { "TLSv1.3", "TLSv1.2" };

  private final TlsContext context;
  private Socket plain;
  private final boolean closePlain;

  private final Object handshake = new Object();
  private final Object reading = new Object();
  private final Object writing = new Object();
  private final Object engine = new Object();

  /** Belongs to "engine", 0: not yet or no more */
  private int tls;
  private String host;
  private int port;
  /** The older session to go on with */
  private TlsSession older;
  private volatile TlsSession session;
  private volatile boolean closed;
  /** A thread is sending, which can take any time */
  private volatile boolean sending;
  private IOException failure;
  private boolean shaking;
  private boolean nothingFits;

  private InputStream plainIn;
  private OutputStream plainOut;
  /** From the network, not yet given to Tls; belongs to "reading" */
  private byte[] input;
  private int inputStart, inputEnd;
  private boolean inputDone;
  /** For the network; belongs to "writing" */
  private byte[] output;

  private final TlsInput in = new TlsInput();
  private final TlsOutput out = new TlsOutput();

  private ArrayList listeners;
  private String[] suites = TlsSession.SUITES;
  private String[] protocols = PROTOCOLS;
  private boolean client = true, createSession = true, needAuth, wantAuth;

  /** closePlain: close() also closes the other socket, which can be null at first */
  TlsSocket(TlsContext context, Socket plain, boolean closePlain)
  {
    this.context = context;
    this.plain = plain;
    this.closePlain = closePlain;
  }

  /** Computes what is possible without the server, which need not wait then */
  void prepare(String name, int number) throws IOException
  {
    host = name;
    port = number;
    older = context.find(name, number);
    synchronized (engine)
      {
        create();
        // TLS 1.3 needs new keys even to go on with an older session
        if (older == null || older.resume() == null)
          Tls.prepare(tls);
      }
  }

  private void create() throws IOException
  {
    if (tls != 0 || closed)
      return;
    // the name goes to the server, but not if it is an address
    boolean isName = false;
    for (int i = 0; host != null && i < host.length(); i++)
      if (host.charAt(i) != '.' && (host.charAt(i) < '0' || host.charAt(i) > '9'))
        isName = true;
    tls = Tls.create(isName ? host : null);
    if (tls == 0)
      throw new SSLException("Out of memory for a TLS connection");
  }

  /**
   * The server has said that nothing fits. It may have a key for the curve
   * P-384, which is not offered at first since it takes longer: see
   * allCurves().
   */
  public boolean nothingFits()
  {
    return nothingFits;
  }

  /** For a second try, before the handshake */
  public void allCurves()
  {
    synchronized (engine)
      {
        if (tls != 0)
          Tls.allCurves(tls);
      }
  }

  /** The socket with the connection, if there was none before */
  public void attach(Socket socket)
  {
    if (plain != null)
      throw new IllegalStateException();
    plain = socket;
  }

  protected void finalize() throws Throwable
  {
    free();
    super.finalize();
  }

  private void free()
  {
    synchronized (engine)
      {
        if (tls != 0)
          Tls.free(tls);
        tls = 0;
      }
  }

  // --- the handshake ---

  public void startHandshake() throws IOException
  {
    synchronized (handshake)
      {
        if (session != null)
          return;
        if (failure != null)
          throw (IOException) new SSLException(failure.getMessage()).initCause(failure);
        if (shaking)
          throw new SSLException("The handshake is not finished");
        try
          {
            shaking = true;
            shakeHands();
          }
        catch (IOException e)
          {
            failure = e;
            close();
            throw e;
          }
        finally
          {
            shaking = false;
          }
      }
    if (listeners != null)
      {
        HandshakeCompletedEvent event = new HandshakeCompletedEvent(this, session);
        Object[] all = listeners.toArray();
        for (int i = 0; i < all.length; i++)
          ((HandshakeCompletedListener) all[i]).handshakeCompleted(event);
      }
  }

  /** For Tls.start(): those that are enabled, and have a suite that is */
  private int versions()
  {
    int versions = 0;
    for (int i = 0; i < suites.length; i++)
      {
        boolean modern = TlsSession.isModern(suites[i]);
        if (java.util.Arrays.asList(protocols).contains(modern ? "TLSv1.3" : "TLSv1.2"))
          versions |= modern ? Tls.VERSION_13 : Tls.VERSION_12;
      }
    return versions;
  }

  /** TLS 1.3: the server has sent something for the next connection. Needs "engine" */
  private void keepTicket(TlsSession s)
  {
    if ((Tls.state(tls) & Tls.TICKET) == 0)
      return;
    s.setTicket(Tls.ticket(tls));
    context.remember(s);
  }

  private void shakeHands() throws IOException
  {
    if (closed)
      throw new SocketException("Socket is closed");
    if (plain == null || ! plain.isConnected())
      throw new SocketException("Socket is not connected");
    if (! client)
      throw new SSLHandshakeException("JAmiga can only be the client of a TLS connection");
    int versions = versions();
    if (versions == 0)
      throw new SSLHandshakeException("No appropriate protocol (protocol is disabled or cipher suites are inappropriate)");
    // This takes seconds: not if it cannot end well
    if (context.trust() instanceof Verifier && Verifier.clockProblem() != null)
      throw new SSLHandshakeException(Verifier.clockProblem());

    plainIn = plain.getInputStream();
    plainOut = plain.getOutputStream();
    input = new byte[4096];
    output = new byte[4096];
    synchronized (engine)
      {
        create();
        Tls.start(tls, versions, older == null ? null : older.resume(), older == null ? null : older.ticket());
      }
    int state;
    synchronized (reading)
      {
        while (((state = send()) & (Tls.CONNECTED | Tls.CLOSED)) == 0)
          receive();
      }
    if ((state & Tls.CLOSED) != 0)
      throw closed ? (IOException) new SocketException("Socket closed") : new SSLHandshakeException(problem());

    TlsSession s;
    synchronized (engine)
      {
        if (tls == 0)
          throw new SocketException("Socket closed");
        if (Tls.resumed(tls))
          {
            s = older;
            s.use();
            Tls.trust(tls);
          }
        else
          {
            if (! createSession)
              throw new SSLHandshakeException("No new sessions are allowed");
            if (older != null)
              context.forget(older);
            s = check();
          }
        if (! java.util.Arrays.asList(suites).contains(s.getCipherSuite()))
          throw new SSLHandshakeException("The server wants " + s.getCipherSuite() + ", which is not enabled");
        context.remember(s);
        keepTicket(s);
      }
    older = null;
    session = s;
  }

  /** Is this the right server? */
  private TlsSession check() throws IOException
  {
    ArrayList list = new ArrayList(4);
    byte[] certificate;
    while ((certificate = Tls.certificate(tls, list.size())) != null)
      list.add(certificate);
    byte[][] chain = (byte[][]) list.toArray(new byte[list.size()][]);
    byte[] data = Tls.session(tls);
    if (context.trust() instanceof Verifier)
      {
        String problem = ((Verifier) context.trust()).verify(tls);
        if (problem != null)
          throw new SSLHandshakeException(problem);
      }
    else
      {
        try
          {
            context.trust().checkServerTrusted(Verifier.toCertificates(chain), TlsSession.authType(data));
          }
        catch (CertificateException e)
          {
            throw (IOException) new SSLHandshakeException(e.toString()).initCause(e);
          }
        if (Tls.trust(tls) != 1)
          throw new SSLHandshakeException("No certificate from the server");
      }
    return new TlsSession(context, host, port, data, chain);
  }

  /** The certificate of the server is for this name or address */
  public boolean matches(String name)
  {
    TlsSession s = session;
    synchronized (engine)
      {
        return s != null && tls != 0 && s.matches(tls, name);
      }
  }

  /** What Tls.error() means */
  private String problem()
  {
    int error;
    synchronized (engine)
      {
        error = tls == 0 ? 0 : Tls.error(tls);
      }
    if (error == 2048)
      return "The server chose TLS 1.2, but knows TLS 1.3: somebody may have changed the connection";
    if (error >= 1024)
      return "TLS 1.3 error " + (error - 1024);
    if (error >= 512)
      return "Error " + (error - 512) + " when sending to the server";
    if (error >= 256)
      switch (error - 256)
        {
        case 40:
          nothingFits = true;
          return "Received fatal alert: handshake_failure (the server knows nothing that JAmiga knows)";
        case 70:
          return "Received fatal alert: protocol_version (the server knows none of the TLS versions that are enabled)";
        case 80:
          return "Received fatal alert: internal_error";
        case 112:
          return "Received fatal alert: unrecognized_name";
        default:
          return "Received fatal alert " + (error - 256);
        }
    switch (error)
      {
      case 0:
        return "The server has ended the connection";
      case 3:
        return "Unsupported or unrecognized SSL message: the server does not use TLS";
      case 4:
      case 9:
        return "Unsupported or unrecognized SSL message";
      case 7:
        return "Damaged data from the server";
      case 27:
        return "The signature of the server is wrong";
      default:
        return "TLS error " + error;
      }
  }

  // --- bytes to and from the network ---

  /** Sends what Tls has for the server. Returns Tls.state() */
  private int send() throws IOException
  {
    synchronized (writing)
      {
        for (;;)
          {
            int n, state;
            synchronized (engine)
              {
                n = tls == 0 ? 0 : Tls.toSend(tls, output);
                state = Tls.state(tls);
              }
            if (n == 0)
              return state;
            sending = true;
            try
              {
                plainOut.write(output, 0, n);
              }
            finally
              {
                sending = false;
              }
          }
      }
  }

  /** Waits for bytes from the server and gives them to Tls */
  private void receive() throws IOException
  {
    if (inputStart == inputEnd)
      {
        inputStart = inputEnd = 0;
        int n = plainIn.read(input, 0, input.length);
        if (n < 0)
          {
            if (session == null)
              throw new SSLHandshakeException("Remote host closed connection during handshake");
            inputDone = true;
            return;
          }
        inputEnd = n;
      }
    synchronized (engine)
      {
        if (tls != 0)
          {
            inputStart += Tls.received(tls, input, inputStart, inputEnd - inputStart);
            if (session != null)
              keepTicket(session);
          }
      }
  }

  /** From the program's view; wait: until there is something */
  private int receive(byte[] b, int offset, int length, boolean wait) throws IOException
  {
    for (;;)
      {
        int state;
        synchronized (engine)
          {
            if (closed || tls == 0)
              throw new SocketException("Socket closed");
            int n = Tls.read(tls, b, offset, length);
            if (n > 0)
              return n;
            state = Tls.state(tls);
          }
        if ((state & Tls.CLOSED) != 0)
          {
            int error;
            synchronized (engine)
              {
                error = Tls.error(tls);
              }
            if (error != 0)
              throw new SSLException(problem());
            return -1;
          }
        // as the JDK: many servers just end the connection
        if (inputDone)
          return -1;
        if ((state & Tls.SEND) != 0)
          {
            send();
            continue;
          }
        if (! wait && inputStart == inputEnd)
          return 0;
        receive();
      }
  }

  /**
   * What the program reads. One piece of up to 16 KB is decrypted at once
   * and stays in the library, "ahead" is for the calls for a single byte.
   */
  private final class TlsInput extends InputStream
  {
    private byte[] ahead;
    private int start, end;

    public int read() throws IOException
    {
      if (session == null)
        startHandshake();
      synchronized (reading)
        {
          if (closed)
            throw new SocketException("Socket closed");
          if (start == end && ! fill(true))
            return -1;
          return ahead[start++] & 0xff;
        }
    }

    private boolean fill(boolean wait) throws IOException
    {
      if (ahead == null)
        ahead = new byte[512];
      start = end = 0;
      int n = receive(ahead, 0, ahead.length, wait);
      if (n > 0)
        end = n;
      return n > 0;
    }

    public int read(byte[] b, int offset, int length) throws IOException
    {
      if (offset < 0 || length < 0 || offset > b.length - length)
        throw new ArrayIndexOutOfBoundsException();
      if (length == 0)
        return 0;
      if (session == null)
        startHandshake();
      synchronized (reading)
        {
          if (closed)
            throw new SocketException("Socket closed");
          if (start < end)
            {
              int n = Math.min(length, end - start);
              System.arraycopy(ahead, start, b, offset, n);
              start += n;
              return n;
            }
          return receive(b, offset, length, true);
        }
    }

    public int available() throws IOException
    {
      if (closed)
        throw new SocketException("Socket closed");
      if (session == null)
        return 0;
      synchronized (reading)
        {
          if (start == end)
            fill(false);
          return end - start;
        }
    }

    public void close() throws IOException
    {
      TlsSocket.this.close();
    }
  }

  private final class TlsOutput extends OutputStream
  {
    public void write(int b) throws IOException
    {
      write(new byte[] { (byte) b }, 0, 1);
    }

    public void write(byte[] b, int offset, int length) throws IOException
    {
      if (offset < 0 || length < 0 || offset > b.length - length)
        throw new ArrayIndexOutOfBoundsException();
      if (closed)
        throw new SocketException("Socket closed");
      if (session == null)
        startHandshake();
      synchronized (writing)
        {
          while (length > 0)
            {
              int n;
              synchronized (engine)
                {
                  if (closed || tls == 0)
                    throw new SocketException("Socket closed");
                  n = Tls.write(tls, b, offset, length);
                  offset += n;
                  length -= n;
                  if (length == 0)
                    Tls.flush(tls);
                }
              int state = send();
              if (n == 0 && (state & Tls.WRITE) == 0)
                throw new SSLException(problem());
            }
        }
    }

    public void close() throws IOException
    {
      TlsSocket.this.close();
    }
  }

  public InputStream getInputStream() throws IOException
  {
    checkOpen();
    return in;
  }

  public OutputStream getOutputStream() throws IOException
  {
    checkOpen();
    return out;
  }

  private void checkOpen() throws SocketException
  {
    if (closed)
      throw new SocketException("Socket is closed");
    if (! isConnected())
      throw new SocketException("Socket is not connected");
  }

  public void close() throws IOException
  {
    synchronized (engine)
      {
        if (closed)
          return;
        closed = true;
      }
    try
      {
        // "This is the end", unless that could take long
        if (session != null && ! sending)
          {
            synchronized (engine)
              {
                Tls.close(tls);
              }
            send();
          }
      }
    catch (IOException e)
      {
        // the server has gone already
      }
    finally
      {
        try
          {
            if (closePlain && plain != null)
              plain.close();
          }
        finally
          {
            free();
          }
      }
  }

  // --- SSLSocket ---

  public SSLSession getSession()
  {
    if (session == null)
      try
        {
          startHandshake();
        }
      catch (IOException e)
        {
          // as the JDK: a session that is none
          return new TlsSession(context, null, port, new byte[86], new byte[0][]);
        }
    return session;
  }

  public synchronized void addHandshakeCompletedListener(HandshakeCompletedListener listener)
  {
    if (listener == null)
      throw new IllegalArgumentException("listener is null");
    if (listeners == null)
      listeners = new ArrayList();
    listeners.add(listener);
  }

  public synchronized void removeHandshakeCompletedListener(HandshakeCompletedListener listener)
  {
    if (listeners == null || ! listeners.remove(listener))
      throw new IllegalArgumentException("no such listener");
  }

  public String[] getSupportedCipherSuites()
  {
    return (String[]) TlsSession.SUITES.clone();
  }

  public String[] getEnabledCipherSuites()
  {
    return (String[]) suites.clone();
  }

  /** The server chooses from all; if its choice is not in the list, that is an error */
  public void setEnabledCipherSuites(String[] list)
  {
    suites = check(list, TlsSession.SUITES, "Unsupported ciphersuite ");
  }

  public String[] getSupportedProtocols()
  {
    return (String[]) PROTOCOLS.clone();
  }

  public String[] getEnabledProtocols()
  {
    return (String[]) protocols.clone();
  }

  public void setEnabledProtocols(String[] list)
  {
    protocols = check(list, PROTOCOLS, "Unsupported protocol ");
  }

  private static String[] check(String[] list, String[] known, String message)
  {
    for (int i = 0; i < list.length; i++)
      if (! java.util.Arrays.asList(known).contains(list[i]))
        throw new IllegalArgumentException(message + list[i]);
    return (String[]) list.clone();
  }

  public boolean getEnableSessionCreation()
  {
    return createSession;
  }

  public void setEnableSessionCreation(boolean on)
  {
    createSession = on;
  }

  public boolean getUseClientMode()
  {
    return client;
  }

  public void setUseClientMode(boolean on)
  {
    client = on;
  }

  public boolean getNeedClientAuth()
  {
    return needAuth;
  }

  public void setNeedClientAuth(boolean on)
  {
    needAuth = on;
  }

  public boolean getWantClientAuth()
  {
    return wantAuth;
  }

  public void setWantClientAuth(boolean on)
  {
    wantAuth = on;
  }

  // --- Socket: all this is the matter of the other one ---

  public void bind(SocketAddress address) throws IOException
  {
    plain.bind(address);
  }

  public void connect(SocketAddress address) throws IOException
  {
    connect(address, 0);
  }

  public void connect(SocketAddress address, int timeout) throws IOException
  {
    if (closed)
      throw new SocketException("Socket is closed");
    if (host == null && address instanceof InetSocketAddress && ! ((InetSocketAddress) address).isUnresolved())
      {
        InetSocketAddress a = (InetSocketAddress) address;
        // the name only if it is known: "name/1.2.3.4"
        String s = a.getAddress().toString();
        int slash = s.indexOf('/');
        prepare(slash > 0 ? s.substring(0, slash) : s.substring(slash + 1), a.getPort());
      }
    plain.connect(address, timeout);
  }

  public InetAddress getInetAddress()
  {
    return plain == null ? null : plain.getInetAddress();
  }

  public InetAddress getLocalAddress()
  {
    return plain == null ? null : plain.getLocalAddress();
  }

  public int getPort()
  {
    return plain == null ? 0 : plain.getPort();
  }

  public int getLocalPort()
  {
    return plain == null ? -1 : plain.getLocalPort();
  }

  public SocketAddress getLocalSocketAddress()
  {
    return plain == null ? null : plain.getLocalSocketAddress();
  }

  public SocketAddress getRemoteSocketAddress()
  {
    return plain == null ? null : plain.getRemoteSocketAddress();
  }

  public SocketChannel getChannel()
  {
    return null;
  }

  public boolean isConnected()
  {
    return plain != null && plain.isConnected();
  }

  public boolean isBound()
  {
    return plain != null && plain.isBound();
  }

  public boolean isClosed()
  {
    return closed;
  }

  public boolean isInputShutdown()
  {
    return false;
  }

  public boolean isOutputShutdown()
  {
    return false;
  }

  public void shutdownInput() throws IOException
  {
    throw new UnsupportedOperationException("The method shutdownInput() is not supported in SSLSocket");
  }

  public void shutdownOutput() throws IOException
  {
    throw new UnsupportedOperationException("The method shutdownOutput() is not supported in SSLSocket");
  }

  public void sendUrgentData(int data) throws IOException
  {
    throw new SocketException("This method is not supported by SSLSockets");
  }

  public void setTcpNoDelay(boolean on) throws SocketException
  {
    plain.setTcpNoDelay(on);
  }

  public boolean getTcpNoDelay() throws SocketException
  {
    return plain.getTcpNoDelay();
  }

  public void setSoLinger(boolean on, int linger) throws SocketException
  {
    plain.setSoLinger(on, linger);
  }

  public int getSoLinger() throws SocketException
  {
    return plain.getSoLinger();
  }

  public void setOOBInline(boolean on) throws SocketException
  {
    throw new SocketException("This method is ineffective, since sending urgent data is not supported by SSLSockets");
  }

  public boolean getOOBInline() throws SocketException
  {
    throw new SocketException("This method is ineffective, since sending urgent data is not supported by SSLSockets");
  }

  public void setSoTimeout(int timeout) throws SocketException
  {
    plain.setSoTimeout(timeout);
  }

  public int getSoTimeout() throws SocketException
  {
    return plain.getSoTimeout();
  }

  public void setSendBufferSize(int size) throws SocketException
  {
    plain.setSendBufferSize(size);
  }

  public int getSendBufferSize() throws SocketException
  {
    return plain.getSendBufferSize();
  }

  public void setReceiveBufferSize(int size) throws SocketException
  {
    plain.setReceiveBufferSize(size);
  }

  public int getReceiveBufferSize() throws SocketException
  {
    return plain.getReceiveBufferSize();
  }

  public void setKeepAlive(boolean on) throws SocketException
  {
    plain.setKeepAlive(on);
  }

  public boolean getKeepAlive() throws SocketException
  {
    return plain.getKeepAlive();
  }

  public void setTrafficClass(int tc) throws SocketException
  {
    plain.setTrafficClass(tc);
  }

  public int getTrafficClass() throws SocketException
  {
    return plain.getTrafficClass();
  }

  public void setReuseAddress(boolean on) throws SocketException
  {
    plain.setReuseAddress(on);
  }

  public boolean getReuseAddress() throws SocketException
  {
    return plain.getReuseAddress();
  }

  public String toString()
  {
    return "SSLSocket[" + (plain == null ? "unconnected" : plain.toString()) + "]";
  }
}
