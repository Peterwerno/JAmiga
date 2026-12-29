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

package de.jamiga.crypto;

/**
 * The routines of javacrypto.library (java-crypto/). They keep nothing: all
 * states are arrays of Java, and the callers have checked all offsets.
 */
final class Native
{
  // hash algorithms; SHA-224 and SHA-384 are 2 and 3 with another start
  static final int MD5 = 0;
  static final int SHA1 = 1;
  static final int SHA256 = 2;
  static final int SHA512 = 3;

  // ciphers
  static final int AES = 0;
  static final int DES = 1;
  static final int DESEDE = 2;
  static final int BLOWFISH = 3;
  static final int RC2 = 4;
  static final int RC4 = 5;

  // modes
  static final int ECB = 0;
  static final int CBC = 1;
  static final int PCBC = 2;
  static final int CTR = 3;
  static final int OFB = 4;
  static final int CFB = 5;

  static
  {
    System.loadLibrary("javacrypto");
  }

  private Native()
  {
  }

  /** Whole blocks of 64 bytes, with SHA-512 128 */
  static native void hash(int algorithm, int[] state, byte[] data, int offset, int blocks);

  /** data = hash(data and suffix), count times; both together have at most 55 bytes */
  static native void repeat(int algorithm, byte[] data, byte[] suffix, int count);

  /** PBKDF2: u = HMAC(u), t = t ^ u, count times, with the states of the HMAC after its first blocks */
  static native void derive(int algorithm, int[] inner, int[] outer, byte[] u, byte[] t, int count);

  /**
   * A cipher with its key, or null if the length is wrong.
   *
   * @param bits only for RC2
   * @param inverse to decrypt with ECB, CBC or PCBC
   */
  static native int[] key(int algorithm, byte[] key, int bits, boolean inverse);

  /** Whole blocks, or with OFB and CFB whole segments. iv becomes that for the next call. */
  static native void run(int[] cipher, int mode, boolean decrypt, byte[] iv, int segment,
                         byte[] in, int inOffset, byte[] out, int outOffset, int length);

  /** base ^ exponent modulo an odd number; all positive. The base has not more words than the modulus */
  static native byte[] power(byte[] base, byte[] exponent, byte[] modulus);

  /** The first number from this (odd) one on that is a prime for Fermat's test, or null */
  static native byte[] prime(byte[] start);

  /** Fills 32 bytes with a random number */
  static native void seed(byte[] seed);
}
