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

import java.security.AlgorithmParameters;
import java.security.InvalidAlgorithmParameterException;
import java.security.InvalidKeyException;
import java.security.Key;
import java.security.NoSuchAlgorithmException;
import java.security.SecureRandom;
import java.security.spec.AlgorithmParameterSpec;
import javax.crypto.BadPaddingException;
import javax.crypto.CipherSpi;
import javax.crypto.IllegalBlockSizeException;
import javax.crypto.NoSuchPaddingException;
import javax.crypto.ShortBufferException;

/** RC4, also called ARCFOUR */
public final class StreamCipher extends CipherSpi
{
  private int[] start;
  private int[] cipher;

  public StreamCipher()
  {
  }

  protected void engineSetMode(String mode) throws NoSuchAlgorithmException
  {
    if (! mode.equalsIgnoreCase("ECB"))
      throw new NoSuchAlgorithmException("Unsupported mode " + mode);
  }

  protected void engineSetPadding(String padding) throws NoSuchPaddingException
  {
    if (! padding.equalsIgnoreCase("NoPadding"))
      throw new NoSuchPaddingException("Padding must be NoPadding");
  }

  protected int engineGetBlockSize()
  {
    return 0;
  }

  protected int engineGetOutputSize(int length)
  {
    return length;
  }

  protected byte[] engineGetIV()
  {
    return null;
  }

  protected AlgorithmParameters engineGetParameters()
  {
    return null;
  }

  protected void engineInit(int opmode, Key key, SecureRandom random) throws InvalidKeyException
  {
    byte[] k = "RAW".equalsIgnoreCase(key.getFormat()) ? key.getEncoded() : null;
    if (k == null || k.length < 5 || k.length > 128)
      throw new InvalidKeyException("Key length must be between 40 and 1024 bit");
    start = Native.key(Native.RC4, k, 0, false);
    cipher = (int[]) start.clone();
  }

  protected void engineInit(int opmode, Key key, AlgorithmParameterSpec params, SecureRandom random)
    throws InvalidKeyException, InvalidAlgorithmParameterException
  {
    if (params != null)
      throw new InvalidAlgorithmParameterException("Parameters not supported");
    engineInit(opmode, key, random);
  }

  protected void engineInit(int opmode, Key key, AlgorithmParameters params, SecureRandom random)
    throws InvalidKeyException, InvalidAlgorithmParameterException
  {
    if (params != null)
      throw new InvalidAlgorithmParameterException("Parameters not supported");
    engineInit(opmode, key, random);
  }

  protected byte[] engineUpdate(byte[] in, int offset, int length)
  {
    byte[] out = new byte[length];
    if (length > 0)
      Native.run(cipher, 0, false, null, 1, in, offset, out, 0, length);
    return out;
  }

  protected int engineUpdate(byte[] in, int offset, int length, byte[] out, int to) throws ShortBufferException
  {
    if (out.length - to < length)
      throw new ShortBufferException("Output buffer too small");
    if (in == out && offset != to)
      System.arraycopy(engineUpdate(in, offset, length), 0, out, to, length);
    else if (length > 0)
      Native.run(cipher, 0, false, null, 1, in, offset, out, to, length);
    return length;
  }

  protected byte[] engineDoFinal(byte[] in, int offset, int length)
  {
    byte[] out = engineUpdate(in, offset, length);
    cipher = (int[]) start.clone();
    return out;
  }

  protected int engineDoFinal(byte[] in, int offset, int length, byte[] out, int to) throws ShortBufferException
  {
    engineUpdate(in, offset, length, out, to);
    cipher = (int[]) start.clone();
    return length;
  }

  protected int engineGetKeySize(Key key) throws InvalidKeyException
  {
    byte[] k = key.getEncoded();
    if (k == null)
      throw new InvalidKeyException("RAW bytes missing");
    return 8 * k.length;
  }

  protected byte[] engineWrap(Key key) throws IllegalBlockSizeException, InvalidKeyException
  {
    byte[] k = key.getEncoded();
    if (k == null || k.length == 0)
      throw new InvalidKeyException("Could not obtain encoded key");
    return engineDoFinal(k, 0, k.length);
  }

  protected Key engineUnwrap(byte[] wrapped, String algorithm, int type)
    throws InvalidKeyException, NoSuchAlgorithmException
  {
    return BlockCipher.toKey(engineDoFinal(wrapped, 0, wrapped.length), algorithm, type);
  }
}
