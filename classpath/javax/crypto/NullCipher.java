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
import java.security.Key;
import java.security.SecureRandom;
import java.security.spec.AlgorithmParameterSpec;

/** Changes nothing */
public class NullCipher extends Cipher
{
  public NullCipher()
  {
    super(new Spi(), null, null);
  }

  private static final class Spi extends CipherSpi
  {
    Spi()
    {
    }

    protected void engineSetMode(String mode)
    {
    }

    protected void engineSetPadding(String padding)
    {
    }

    protected int engineGetBlockSize()
    {
      return 1;
    }

    protected int engineGetOutputSize(int length)
    {
      return length;
    }

    protected byte[] engineGetIV()
    {
      return new byte[8];
    }

    protected AlgorithmParameters engineGetParameters()
    {
      return null;
    }

    protected void engineInit(int opmode, Key key, SecureRandom random)
    {
    }

    protected void engineInit(int opmode, Key key, AlgorithmParameterSpec params, SecureRandom random)
    {
    }

    protected void engineInit(int opmode, Key key, AlgorithmParameters params, SecureRandom random)
    {
    }

    protected byte[] engineUpdate(byte[] input, int offset, int length)
    {
      byte[] b = new byte[length];
      System.arraycopy(input, offset, b, 0, length);
      return b;
    }

    protected int engineUpdate(byte[] input, int offset, int length, byte[] output, int outputOffset)
    {
      System.arraycopy(input, offset, output, outputOffset, length);
      return length;
    }

    protected byte[] engineDoFinal(byte[] input, int offset, int length)
    {
      return engineUpdate(input, offset, length);
    }

    protected int engineDoFinal(byte[] input, int offset, int length, byte[] output, int outputOffset)
    {
      return engineUpdate(input, offset, length, output, outputOffset);
    }

    protected int engineGetKeySize(Key key)
    {
      return 0;
    }
  }
}
