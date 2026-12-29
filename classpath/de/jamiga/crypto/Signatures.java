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

import java.io.IOException;
import java.math.BigInteger;
import java.security.InvalidKeyException;
import java.security.InvalidParameterException;
import java.security.PrivateKey;
import java.security.PublicKey;
import java.security.SecureRandom;
import java.security.SignatureException;
import java.security.SignatureSpi;
import java.security.interfaces.DSAParams;
import java.security.interfaces.DSAPrivateKey;
import java.security.interfaces.DSAPublicKey;
import java.security.interfaces.RSAPrivateKey;
import java.security.interfaces.RSAPublicKey;

/** Signatures with RSA (PKCS #1, version 1.5) and DSA */
public abstract class Signatures extends SignatureSpi
{
  final String hash;
  final Digest digest;

  Signatures(String hash)
  {
    this.hash = hash;
    digest = Digest.of(hash);
  }

  protected void engineUpdate(byte b)
  {
    digest.engineUpdate(b);
  }

  protected void engineUpdate(byte[] data, int offset, int length)
  {
    digest.engineUpdate(data, offset, length);
  }

  protected void engineSetParameter(String name, Object value)
  {
    throw new InvalidParameterException("No parameter accepted");
  }

  protected Object engineGetParameter(String name)
  {
    throw new InvalidParameterException("No parameter accepted");
  }

  // --- RSA ---

  private abstract static class Rsa extends Signatures
  {
    private RSAPrivateKey secret;
    private RSAPublicKey open;

    Rsa(String hash)
    {
      super(hash);
    }

    private String oid()
    {
      if (hash.equals("SHA1"))
        return "1.3.14.3.2.26";
      if (hash.startsWith("MD"))
        return "1.2.840.113549.2." + hash.substring(2);
      return "2.16.840.1.101.3.4.2." + (hash.equals("SHA256") ? 1 : hash.equals("SHA384") ? 2 : hash.equals("SHA512")
                                        ? 3 : 4);
    }

    protected void engineInitVerify(PublicKey key) throws InvalidKeyException
    {
      if (! (key instanceof RSAPublicKey))
        throw new InvalidKeyException("Not an RSA public key");
      open = (RSAPublicKey) key;
      secret = null;
      digest.engineReset();
    }

    protected void engineInitSign(PrivateKey key) throws InvalidKeyException
    {
      if (! (key instanceof RSAPrivateKey))
        throw new InvalidKeyException("Not an RSA private key");
      secret = (RSAPrivateKey) key;
      open = null;
      digest.engineReset();
    }

    /** @param parameters a NULL behind the name of the hash, which some leave out */
    private byte[] block(byte[] h, int size, boolean parameters) throws SignatureException
    {
      byte[] id = Der.oid(oid());
      byte[] info = Der.sequence(parameters ? Der.sequence(id, Der.nothing()) : Der.sequence(id), Der.octets(h));
      if (info.length + 11 > size)
        throw new SignatureException("Key is too short for this signature algorithm");
      byte[] b = new byte[size];
      b[1] = 1;
      java.util.Arrays.fill(b, 2, size - info.length - 1, (byte) 255);
      System.arraycopy(info, 0, b, size - info.length, info.length);
      return b;
    }

    protected byte[] engineSign() throws SignatureException
    {
      int size = secret.getModulus().bitLength() + 7 >> 3;
      return Big.bytes(RsaKey.secret(secret, new BigInteger(1, block(digest.engineDigest(), size, true))), size);
    }

    protected boolean engineVerify(byte[] signature) throws SignatureException
    {
      byte[] h = digest.engineDigest();
      int size = open.getModulus().bitLength() + 7 >> 3;
      if (signature.length != size)
        throw new SignatureException("Signature length not correct: got " + signature.length + " but was expecting "
                                     + size);
      BigInteger s = new BigInteger(1, signature);
      if (s.compareTo(open.getModulus()) >= 0)
        return false;
      byte[] b = Big.bytes(RsaKey.open(open, s), size);
      return java.util.Arrays.equals(b, block(h, size, true)) || java.util.Arrays.equals(b, block(h, size, false));
    }
  }

  public static final class Md2Rsa extends Rsa
  {
    public Md2Rsa()
    {
      super("MD2");
    }
  }

  public static final class Md4Rsa extends Rsa
  {
    public Md4Rsa()
    {
      super("MD4");
    }
  }

  public static final class Md5Rsa extends Rsa
  {
    public Md5Rsa()
    {
      super("MD5");
    }
  }

  public static final class Sha1Rsa extends Rsa
  {
    public Sha1Rsa()
    {
      super("SHA1");
    }
  }

  public static final class Sha224Rsa extends Rsa
  {
    public Sha224Rsa()
    {
      super("SHA224");
    }
  }

  public static final class Sha256Rsa extends Rsa
  {
    public Sha256Rsa()
    {
      super("SHA256");
    }
  }

  public static final class Sha384Rsa extends Rsa
  {
    public Sha384Rsa()
    {
      super("SHA384");
    }
  }

  public static final class Sha512Rsa extends Rsa
  {
    public Sha512Rsa()
    {
      super("SHA512");
    }
  }

  // --- DSA ---

  private abstract static class Dsa extends Signatures
  {
    private DSAPrivateKey secret;
    private DSAPublicKey open;

    Dsa(String hash)
    {
      super(hash);
    }

    protected void engineInitVerify(PublicKey key) throws InvalidKeyException
    {
      if (! (key instanceof DSAPublicKey))
        throw new InvalidKeyException("Not a DSA public key");
      open = (DSAPublicKey) key;
      if (open.getParams() == null)
        throw new InvalidKeyException("DSA public key lacks parameters");
      secret = null;
      digest.engineReset();
    }

    protected void engineInitSign(PrivateKey key) throws InvalidKeyException
    {
      if (! (key instanceof DSAPrivateKey))
        throw new InvalidKeyException("Not a DSA private key");
      secret = (DSAPrivateKey) key;
      if (secret.getParams() == null)
        throw new InvalidKeyException("DSA private key lacks parameters");
      open = null;
      digest.engineReset();
    }

    /** The hash, not longer than q */
    private BigInteger number(BigInteger q)
    {
      byte[] h = digest.engineDigest();
      int n = q.bitLength() >> 3;
      if (n >= h.length)
        return new BigInteger(1, h);
      byte[] b = new byte[n];
      System.arraycopy(h, 0, b, 0, n);
      return new BigInteger(1, b);
    }

    protected byte[] engineSign()
    {
      DSAParams params = secret.getParams();
      BigInteger p = params.getP(), q = params.getQ(), h = number(q);
      if (appRandom == null)
        appRandom = new SecureRandom();
      for (;;)
        {
          BigInteger k = Big.below(q, appRandom);
          BigInteger r = Big.power(params.getG(), k, p).mod(q);
          BigInteger s = k.modInverse(q).multiply(h.add(secret.getX().multiply(r))).mod(q);
          if (r.signum() != 0 && s.signum() != 0)
            return Der.sequence(Der.integer(r), Der.integer(s));
        }
    }

    protected boolean engineVerify(byte[] signature) throws SignatureException
    {
      DSAParams params = open.getParams();
      BigInteger p = params.getP(), q = params.getQ(), h = number(q), r, s;
      try
        {
          Der d = new Der(signature).sequence();
          // (some programs leave out the zero in front)
          r = new BigInteger(1, d.integer().toByteArray());
          s = new BigInteger(1, d.integer().toByteArray());
        }
      catch (IOException e)
        {
          throw new SignatureException("error decoding signature bytes.");
        }
      if (r.signum() <= 0 || s.signum() <= 0 || r.compareTo(q) >= 0 || s.compareTo(q) >= 0)
        return false;
      BigInteger w = s.modInverse(q);
      BigInteger a = Big.power(params.getG(), h.multiply(w).mod(q), p);
      BigInteger b = Big.power(open.getY(), r.multiply(w).mod(q), p);
      return a.multiply(b).mod(p).mod(q).equals(r);
    }
  }

  public static final class Sha1Dsa extends Dsa
  {
    public Sha1Dsa()
    {
      super("SHA1");
    }
  }

  public static final class Sha224Dsa extends Dsa
  {
    public Sha224Dsa()
    {
      super("SHA224");
    }
  }

  public static final class Sha256Dsa extends Dsa
  {
    public Sha256Dsa()
    {
      super("SHA256");
    }
  }
}
