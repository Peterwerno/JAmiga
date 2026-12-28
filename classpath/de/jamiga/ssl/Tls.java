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

/**
 * TLS 1.2 and 1.3 from javassl.library (java-ssl/tls.h): bytes from the network go
 * in, bytes for the network come out. A connection is a number, 0 is none.
 * Two threads must not use the same one at the same time.
 */
final class Tls
{
  // state()
  static final int CLOSED = 1;
  /** toSend() has something */
  static final int SEND = 2;
  /** Waits for received() */
  static final int RECEIVE = 4;
  static final int WRITE = 8;
  static final int READ = 16;
  /** The handshake is done; verify() or trust() comes next */
  static final int CONNECTED = 0x100;
  /** ticket() has a new one */
  static final int TICKET = 0x200;

  // versions for start(), a sum
  static final int VERSION_12 = 1;
  static final int VERSION_13 = 2;

  static
  {
    System.loadLibrary("javassl");
  }

  private Tls()
  {
  }

  /** For a server with this name, or null; 0 if there is no memory */
  static native int create(String host);

  /** Before start(): the server may choose P-384, too, which takes longer */
  static native void allCurves(int tls);

  /** Computes the keys, so that the server need not wait for it later */
  static native void prepare(int tls);

  /**
   * Begins the handshake.
   *
   * @param session TLS 1.2: an older one from session(), or null
   * @param ticket TLS 1.3: an older one from ticket(), or null
   */
  static native void start(int tls, int versions, byte[] session, byte[] ticket);

  static native int state(int tls);

  /** 0 or an error of BearSSL or picotls, see TlsSocket.problem() */
  static native int error(int tls);

  /** Returns how many bytes were taken */
  static native int received(int tls, byte[] data, int offset, int length);

  /** Returns how many bytes have to be sent */
  static native int toSend(int tls, byte[] data);

  static native int read(int tls, byte[] data, int offset, int length);

  static native int write(int tls, byte[] data, int offset, int length);

  static native void flush(int tls);

  /** Tells the other side that this is the end */
  static native void close(int tls);

  static native void free(int tls);

  /** Who has signed the next certificate: first bytes of a hash, 0: nobody */
  static native int issuer(int tls);

  /** No roots are needed for the first certificate */
  static native boolean known(int tls);

  /**
   * Checks the next certificate.
   *
   * @param days since the year 0
   * @param seconds of that day
   * @param roots at least those of issuer(), see ci/cacerts.py
   * @param shared these are the usual roots, so other connections may use the result
   * @return 1: verified, 0: go on, or an error, see Verifier.text()
   */
  static native int verify(int tls, int days, int seconds, byte[] roots, int length, boolean shared);

  /** Instead of verify(): somebody else has checked them */
  static native int trust(int tls);

  /** The server took the older session, there are no certificates */
  static native boolean resumed(int tls);

  /** Adds a certificate as if the server had sent it */
  static native boolean add(int tls, byte[] certificate);

  /** The certificate of the server is for this name or address */
  static native boolean matches(int tls, String host);

  /** Certificate number n as it came, or null */
  static native byte[] certificate(int tls, int n);

  /** The keys of this session, for start(). With TLS 1.3 only what was agreed */
  static native byte[] session(int tls);

  /** TLS 1.3: the latest that the server has sent to go on later, or null */
  static native byte[] ticket(int tls);

  /** Root entries for a certificate, or null if it is not usable */
  static native byte[] makeRoot(byte[] certificate);
}
