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

import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.ObjectInputStream;
import java.io.ObjectOutputStream;
import java.io.ObjectStreamClass;
import java.io.Serializable;
import java.security.AlgorithmParameters;
import java.security.InvalidAlgorithmParameterException;
import java.security.InvalidKeyException;
import java.security.Key;
import java.security.NoSuchAlgorithmException;
import java.security.NoSuchProviderException;

/** An object that is written encrypted */
public class SealedObject implements Serializable
{
  private static final long serialVersionUID = 4482838265551344752L;

  private byte[] encryptedContent;
  private String sealAlg;
  private String paramsAlg;
  protected byte[] encodedParams;

  public SealedObject(Serializable object, Cipher cipher) throws IOException, IllegalBlockSizeException
  {
    ByteArrayOutputStream b = new ByteArrayOutputStream();
    ObjectOutputStream o = new ObjectOutputStream(b);
    o.writeObject(object);
    o.close();
    try
      {
        encryptedContent = cipher.doFinal(b.toByteArray());
      }
    catch (BadPaddingException e)
      {
        // only when it decrypts
      }
    AlgorithmParameters p = cipher.getParameters();
    if (p != null)
      {
        encodedParams = p.getEncoded();
        paramsAlg = p.getAlgorithm();
      }
    sealAlg = cipher.getAlgorithm();
  }

  protected SealedObject(SealedObject o)
  {
    encryptedContent = (byte[]) o.encryptedContent.clone();
    sealAlg = o.sealAlg;
    paramsAlg = o.paramsAlg;
    encodedParams = o.encodedParams == null ? null : (byte[]) o.encodedParams.clone();
  }

  public final String getAlgorithm()
  {
    return sealAlg;
  }

  public final Object getObject(Key key)
    throws IOException, ClassNotFoundException, NoSuchAlgorithmException, InvalidKeyException
  {
    if (key == null)
      throw new NullPointerException("key is null");
    try
      {
        return unseal(key, null);
      }
    catch (NoSuchProviderException e)
      {
        throw new NoSuchAlgorithmException("algorithm not found");
      }
  }

  public final Object getObject(Key key, String provider)
    throws IOException, ClassNotFoundException, NoSuchAlgorithmException, NoSuchProviderException, InvalidKeyException
  {
    if (key == null)
      throw new NullPointerException("key is null");
    if (provider == null || provider.length() == 0)
      throw new IllegalArgumentException("missing provider");
    return unseal(key, provider);
  }

  private Object unseal(Key key, String provider)
    throws IOException, ClassNotFoundException, NoSuchAlgorithmException, NoSuchProviderException, InvalidKeyException
  {
    try
      {
        AlgorithmParameters p = null;
        if (encodedParams != null)
          {
            p = provider == null ? AlgorithmParameters.getInstance(paramsAlg)
              : AlgorithmParameters.getInstance(paramsAlg, provider);
            p.init(encodedParams);
          }
        Cipher c = provider == null ? Cipher.getInstance(sealAlg) : Cipher.getInstance(sealAlg, provider);
        if (p == null)
          c.init(Cipher.DECRYPT_MODE, key);
        else
          c.init(Cipher.DECRYPT_MODE, key, p);
        return getObject(c);
      }
    catch (NoSuchPaddingException e)
      {
        throw new NoSuchAlgorithmException("Padding that was used in sealing operation not available");
      }
    catch (InvalidAlgorithmParameterException e)
      {
        throw new RuntimeException(e.getMessage());
      }
    catch (IllegalBlockSizeException e)
      {
        throw new InvalidKeyException(e.getMessage());
      }
    catch (BadPaddingException e)
      {
        throw new InvalidKeyException(e.getMessage());
      }
  }

  public final Object getObject(Cipher cipher)
    throws IOException, ClassNotFoundException, IllegalBlockSizeException, BadPaddingException
  {
    return new Reader(new ByteArrayInputStream(cipher.doFinal(encryptedContent))).readObject();
  }

  /** Finds the classes of the program */
  private static final class Reader extends ObjectInputStream
  {
    Reader(InputStream in) throws IOException
    {
      super(in);
    }

    protected Class resolveClass(ObjectStreamClass c) throws IOException, ClassNotFoundException
    {
      ClassLoader loader = Thread.currentThread().getContextClassLoader();
      if (loader != null)
        try
          {
            return Class.forName(c.getName(), false, loader);
          }
        catch (ClassNotFoundException e)
          {
            // primitive types and others
          }
      return super.resolveClass(c);
    }
  }
}
