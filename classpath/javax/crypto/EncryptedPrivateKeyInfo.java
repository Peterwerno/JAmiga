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

import de.jamiga.crypto.KeyInfo;
import java.io.IOException;
import java.security.AlgorithmParameters;
import java.security.NoSuchAlgorithmException;
import java.security.spec.InvalidKeySpecException;
import java.security.spec.PKCS8EncodedKeySpec;

/** A private key that is encrypted, with the name of the cipher (PKCS #8) */
public class EncryptedPrivateKeyInfo
{
  private final KeyInfo info;
  private byte[] encoded;

  public EncryptedPrivateKeyInfo(byte[] encoded) throws IOException
  {
    if (encoded == null)
      throw new NullPointerException("the encoded parameter must be non-null");
    this.encoded = (byte[]) encoded.clone();
    info = new KeyInfo(encoded);
  }

  public EncryptedPrivateKeyInfo(String algorithm, byte[] data) throws NoSuchAlgorithmException
  {
    if (algorithm == null)
      throw new NullPointerException("the algName parameter must be non-null");
    info = new KeyInfo(algorithm, null, check(data));
  }

  public EncryptedPrivateKeyInfo(AlgorithmParameters params, byte[] data) throws NoSuchAlgorithmException
  {
    if (params == null)
      throw new NullPointerException("algParams must be non-null");
    info = new KeyInfo(params.getAlgorithm(), params, check(data));
  }

  private static byte[] check(byte[] data)
  {
    if (data == null)
      throw new NullPointerException("the encryptedData parameter must be non-null");
    if (data.length == 0)
      throw new IllegalArgumentException("the encryptedData parameter must not be empty");
    return (byte[]) data.clone();
  }

  public String getAlgName()
  {
    return info.name;
  }

  public AlgorithmParameters getAlgParameters()
  {
    return info.params;
  }

  public byte[] getEncryptedData()
  {
    return (byte[]) info.data.clone();
  }

  public PKCS8EncodedKeySpec getKeySpec(Cipher cipher) throws InvalidKeySpecException
  {
    try
      {
        byte[] key = cipher.doFinal(info.data);
        KeyInfo.check(key);
        return new PKCS8EncodedKeySpec(key);
      }
    catch (IllegalStateException e)
      {
        throw new InvalidKeySpecException("Cannot retrieve the PKCS8EncodedKeySpec: " + e.getMessage());
      }
    catch (IllegalBlockSizeException e)
      {
        throw new InvalidKeySpecException("Cannot retrieve the PKCS8EncodedKeySpec: " + e.getMessage());
      }
    catch (BadPaddingException e)
      {
        throw new InvalidKeySpecException("Cannot retrieve the PKCS8EncodedKeySpec: " + e.getMessage());
      }
    catch (IOException e)
      {
        throw new InvalidKeySpecException("Cannot retrieve the PKCS8EncodedKeySpec: " + e.getMessage());
      }
  }

  public byte[] getEncoded() throws IOException
  {
    if (encoded == null)
      encoded = info.encode();
    return (byte[]) encoded.clone();
  }
}
