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
import java.security.AlgorithmParametersSpi;
import java.security.spec.AlgorithmParameterSpec;
import java.security.spec.DSAParameterSpec;
import java.security.spec.InvalidParameterSpecException;
import javax.crypto.spec.DHParameterSpec;
import javax.crypto.spec.IvParameterSpec;
import javax.crypto.spec.PBEParameterSpec;
import javax.crypto.spec.RC2ParameterSpec;

/** Parameters of algorithms, as objects and encoded */
public abstract class Params extends AlgorithmParametersSpi
{
  AlgorithmParameterSpec spec;

  Params()
  {
  }

  /** null: this one is not possible here */
  abstract AlgorithmParameterSpec check(AlgorithmParameterSpec spec) throws InvalidParameterSpecException;

  abstract byte[] encode();

  abstract AlgorithmParameterSpec decode(byte[] data) throws IOException;

  protected void engineInit(AlgorithmParameterSpec s) throws InvalidParameterSpecException
  {
    AlgorithmParameterSpec checked = check(s);
    if (checked == null)
      throw new InvalidParameterSpecException("Inappropriate parameter specification");
    spec = checked;
  }

  protected void engineInit(byte[] data) throws IOException
  {
    spec = decode(data);
  }

  protected void engineInit(byte[] data, String format) throws IOException
  {
    engineInit(data);
  }

  protected AlgorithmParameterSpec engineGetParameterSpec(Class type) throws InvalidParameterSpecException
  {
    if (spec == null || ! type.isInstance(spec))
      throw new InvalidParameterSpecException("Inappropriate parameter specification");
    return spec;
  }

  protected byte[] engineGetEncoded() throws IOException
  {
    if (spec == null)
      throw new IOException("not initialized");
    return encode();
  }

  protected byte[] engineGetEncoded(String format) throws IOException
  {
    return engineGetEncoded();
  }

  static String hex(byte[] b)
  {
    StringBuffer s = new StringBuffer();
    for (int i = 0; i < b.length; i++)
      s.append(Character.forDigit(b[i] >> 4 & 15, 16)).append(Character.forDigit(b[i] & 15, 16));
    return s.toString();
  }

  protected String engineToString()
  {
    return spec == null ? null : text();
  }

  abstract String text();

  /** An IV */
  public static class Iv8 extends Params
  {
    private final int size;

    public Iv8()
    {
      this(8);
    }

    Iv8(int size)
    {
      this.size = size;
    }

    AlgorithmParameterSpec check(AlgorithmParameterSpec s) throws InvalidParameterSpecException
    {
      if (! (s instanceof IvParameterSpec))
        return null;
      byte[] iv = ((IvParameterSpec) s).getIV();
      if (iv.length != size)
        throw new InvalidParameterSpecException("IV not " + size + " bytes long");
      return new IvParameterSpec(iv);
    }

    byte[] encode()
    {
      return Der.octets(((IvParameterSpec) spec).getIV());
    }

    AlgorithmParameterSpec decode(byte[] data) throws IOException
    {
      byte[] iv = new Der(data).octets();
      if (iv.length != size)
        throw new IOException("IV not " + size + " bytes long");
      return new IvParameterSpec(iv);
    }

    String text()
    {
      return "\n    iv:[" + hex(((IvParameterSpec) spec).getIV()) + "]\n";
    }
  }

  public static final class Iv16 extends Iv8
  {
    public Iv16()
    {
      super(16);
    }
  }

  public static final class Rc2 extends Params
  {
    public Rc2()
    {
    }

    AlgorithmParameterSpec check(AlgorithmParameterSpec s)
    {
      return s instanceof RC2ParameterSpec ? s : s instanceof IvParameterSpec
        ? new RC2ParameterSpec(0, ((IvParameterSpec) s).getIV()) : null;
    }

    byte[] encode()
    {
      RC2ParameterSpec s = (RC2ParameterSpec) spec;
      int bits = s.getEffectiveKeyBits();
      byte[] iv = Der.octets(s.getIV());
      if (bits == 0)
        return iv;
      // RFC 2268, 6: the numbers below 256 are mixed
      int version = bits >= 256 ? bits : number(bits);
      return Der.sequence(Der.integer(version), iv);
    }

    private static int number(int bits)
    {
      return bits == 40 ? 160 : bits == 64 ? 120 : bits == 128 ? 58 : bits;
    }

    AlgorithmParameterSpec decode(byte[] data) throws IOException
    {
      Der d = new Der(data);
      if (d.peek() != Der.SEQUENCE)
        return new RC2ParameterSpec(0, iv(d));
      d = d.sequence();
      int version = d.integer().intValue();
      return new RC2ParameterSpec(version == 160 ? 40 : version == 120 ? 64 : version == 58 ? 128 : version, iv(d));
    }

    private static byte[] iv(Der d) throws IOException
    {
      byte[] iv = d.octets();
      if (iv.length != 8)
        throw new IOException("IV not 8 bytes long");
      return iv;
    }

    String text()
    {
      return "\n    iv:[" + hex(((RC2ParameterSpec) spec).getIV()) + "]\n";
    }
  }

  /** Salt and count */
  public static final class Pbe extends Params
  {
    public Pbe()
    {
    }

    AlgorithmParameterSpec check(AlgorithmParameterSpec s)
    {
      return s instanceof PBEParameterSpec ? s : null;
    }

    byte[] encode()
    {
      PBEParameterSpec s = (PBEParameterSpec) spec;
      return Der.sequence(Der.octets(s.getSalt()), Der.integer(s.getIterationCount()));
    }

    AlgorithmParameterSpec decode(byte[] data) throws IOException
    {
      Der d = new Der(data).sequence();
      return new PBEParameterSpec(d.octets(), d.integer().intValue());
    }

    String text()
    {
      PBEParameterSpec s = (PBEParameterSpec) spec;
      return "\n    salt:[" + hex(s.getSalt()) + "]\n    iterationCount:\n" + s.getIterationCount() + "\n";
    }
  }

  public static final class Dsa extends Params
  {
    public Dsa()
    {
    }

    AlgorithmParameterSpec check(AlgorithmParameterSpec s)
    {
      return s instanceof DSAParameterSpec ? s : null;
    }

    byte[] encode()
    {
      DSAParameterSpec s = (DSAParameterSpec) spec;
      return DsaKey.params(s.getP(), s.getQ(), s.getG());
    }

    AlgorithmParameterSpec decode(byte[] data) throws IOException
    {
      Der d = new Der(data).sequence();
      return new DSAParameterSpec(d.integer(), d.integer(), d.integer());
    }

    String text()
    {
      DSAParameterSpec s = (DSAParameterSpec) spec;
      return "\n\tp: " + s.getP().toString(16) + "\n\tq: " + s.getQ().toString(16) + "\n\tg: "
        + s.getG().toString(16) + "\n";
    }
  }

  public static final class Dh extends Params
  {
    public Dh()
    {
    }

    AlgorithmParameterSpec check(AlgorithmParameterSpec s)
    {
      return s instanceof DHParameterSpec ? s : null;
    }

    byte[] encode()
    {
      DHParameterSpec s = (DHParameterSpec) spec;
      return DhKey.params(s.getP(), s.getG(), s.getL());
    }

    AlgorithmParameterSpec decode(byte[] data) throws IOException
    {
      Der d = new Der(data).sequence();
      BigInteger p = d.integer();
      BigInteger g = d.integer();
      return d.more() ? new DHParameterSpec(p, g, d.integer().intValue()) : new DHParameterSpec(p, g);
    }

    String text()
    {
      DHParameterSpec s = (DHParameterSpec) spec;
      return "Diffie-Hellman Parameters:\np:\n" + s.getP().toString(16) + "\ng:\n" + s.getG().toString(16)
        + (s.getL() == 0 ? "" : "\nl:\n    " + s.getL());
    }
  }
}
