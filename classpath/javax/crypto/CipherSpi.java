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

package javax.crypto;

import java.security.AlgorithmParameters;
import java.security.InvalidAlgorithmParameterException;
import java.security.InvalidKeyException;
import java.security.Key;
import java.security.NoSuchAlgorithmException;
import java.security.SecureRandom;
import java.security.spec.AlgorithmParameterSpec;

public abstract class CipherSpi
{
  public CipherSpi()
  {
  }

  protected abstract void engineSetMode(String mode) throws NoSuchAlgorithmException;

  protected abstract void engineSetPadding(String padding) throws NoSuchPaddingException;

  protected abstract int engineGetBlockSize();

  protected abstract int engineGetOutputSize(int length);

  protected abstract byte[] engineGetIV();

  protected abstract AlgorithmParameters engineGetParameters();

  protected abstract void engineInit(int opmode, Key key, SecureRandom random) throws InvalidKeyException;

  protected abstract void engineInit(int opmode, Key key, AlgorithmParameterSpec params, SecureRandom random)
    throws InvalidKeyException, InvalidAlgorithmParameterException;

  protected abstract void engineInit(int opmode, Key key, AlgorithmParameters params, SecureRandom random)
    throws InvalidKeyException, InvalidAlgorithmParameterException;

  protected abstract byte[] engineUpdate(byte[] input, int offset, int length);

  protected abstract int engineUpdate(byte[] input, int offset, int length, byte[] output, int outputOffset)
    throws ShortBufferException;

  protected abstract byte[] engineDoFinal(byte[] input, int offset, int length)
    throws IllegalBlockSizeException, BadPaddingException;

  protected abstract int engineDoFinal(byte[] input, int offset, int length, byte[] output, int outputOffset)
    throws ShortBufferException, IllegalBlockSizeException, BadPaddingException;

  protected byte[] engineWrap(Key key) throws IllegalBlockSizeException, InvalidKeyException
  {
    throw new UnsupportedOperationException();
  }

  protected Key engineUnwrap(byte[] wrapped, String algorithm, int type)
    throws InvalidKeyException, NoSuchAlgorithmException
  {
    throw new UnsupportedOperationException();
  }

  protected int engineGetKeySize(Key key) throws InvalidKeyException
  {
    throw new UnsupportedOperationException();
  }
}
