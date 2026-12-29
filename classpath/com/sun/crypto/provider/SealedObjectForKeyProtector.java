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

package com.sun.crypto.provider;

import java.io.ByteArrayInputStream;
import java.io.DataInputStream;
import java.io.IOException;
import java.io.ObjectInputStream;
import java.io.Serializable;
import java.security.GeneralSecurityException;
import java.security.InvalidKeyException;
import java.security.Key;
import javax.crypto.Cipher;
import javax.crypto.IllegalBlockSizeException;
import javax.crypto.NullCipher;
import javax.crypto.SealedObject;
import javax.crypto.spec.SecretKeySpec;

/** A secret key in a keystore of the type JCEKS: the files have the name of this class */
public final class SealedObjectForKeyProtector extends SealedObject
{
  static final long serialVersionUID = -3650226485480866989L;

  public SealedObjectForKeyProtector(Serializable object, Cipher cipher) throws IOException, IllegalBlockSizeException
  {
    super(object, cipher);
  }

  public byte[] params()
  {
    return encodedParams;
  }

  public Key open(Cipher cipher) throws IOException, ClassNotFoundException, GeneralSecurityException
  {
    Data data = new Data();
    getObject(data);
    byte[] plain = cipher.doFinal(data.spi.seen);
    if (new String(plain, "ISO-8859-1").indexOf("java.security.KeyRep") > 0)
      return keyRep(plain);
    return (Key) new ObjectInputStream(new ByteArrayInputStream(plain)).readObject();
  }

  /**
   * Newer JDKs write keys for DES as java.security.KeyRep, with an enum of
   * Java 5. This finds the name and the bytes in it.
   */
  private static Key keyRep(byte[] b) throws IOException, InvalidKeyException
  {
    for (int i = 0; i + 4 < b.length; i++)
      // the end of the class, then a string
      if (b[i] == 'x' && b[i + 1] == 'p' && b[i + 2] == 't')
        {
          DataInputStream in = new DataInputStream(new ByteArrayInputStream(b, i + 3, b.length - i - 3));
          String algorithm = in.readUTF();
          for (i += 5 + algorithm.length(); i + 6 < b.length; i++)
            if (b[i] == 'x' && b[i + 1] == 'p')
              {
                in = new DataInputStream(new ByteArrayInputStream(b, i + 2, b.length - i - 2));
                int n = in.readInt();
                if (n <= 0 || n > in.available())
                  break;
                byte[] key = new byte[n];
                in.readFully(key);
                return new SecretKeySpec(key, algorithm);
              }
          break;
        }
    throw new InvalidKeyException("Unknown form of the key");
  }

  /** Only gets the encrypted data */
  private static final class Data extends Cipher
  {
    final Spi spi;

    Data() throws InvalidKeyException
    {
      this(new Spi());
    }

    private Data(Spi spi) throws InvalidKeyException
    {
      super(spi, null, "Data");
      this.spi = spi;
      init(DECRYPT_MODE, (Key) null);
    }
  }

  private static final class Spi extends javax.crypto.CipherSpi
  {
    byte[] seen;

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

    protected java.security.AlgorithmParameters engineGetParameters()
    {
      return null;
    }

    protected void engineInit(int opmode, Key key, java.security.SecureRandom random)
    {
    }

    protected void engineInit(int opmode, Key key, java.security.spec.AlgorithmParameterSpec params,
                              java.security.SecureRandom random)
    {
    }

    protected void engineInit(int opmode, Key key, java.security.AlgorithmParameters params,
                              java.security.SecureRandom random)
    {
    }

    protected byte[] engineUpdate(byte[] input, int offset, int length)
    {
      return null;
    }

    protected int engineUpdate(byte[] input, int offset, int length, byte[] output, int outputOffset)
    {
      return 0;
    }

    protected byte[] engineDoFinal(byte[] input, int offset, int length)
    {
      seen = new byte[length];
      System.arraycopy(input, offset, seen, 0, length);
      // null as an object stream
      return new byte[] { (byte) 0xac, (byte) 0xed, 0, 5, 0x70 };
    }

    protected int engineDoFinal(byte[] input, int offset, int length, byte[] output, int outputOffset)
    {
      return 0;
    }

    protected int engineGetKeySize(Key key)
    {
      return 0;
    }
  }
}
