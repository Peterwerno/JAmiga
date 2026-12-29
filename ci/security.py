#!/usr/bin/env python3
"""Corrects java.security of GNU Classpath 0.12 for JAmiga.

The provider "GNU" (classpath/gnu/java/security/provider/Gnu.java) and the
classes behind it are JAmiga's own (classpath/de/jamiga/crypto, with
javacrypto.library): those of 0.12 knew few algorithms and were slow, and
their random numbers could be foreseen. What is left of 0.12 are the
certificates, and SHA, with which java.io.ObjectStreamClass makes numbers
for classes. The rest is about errors in 0.12, see below.

Usage: ci/security.py <classpath-0.12 source dir>
"""
import os
import sys

CP = sys.argv[1]


def patch(name, reps):
    path = os.path.join(CP, name)
    with open(path, encoding="latin-1") as f:
        s = f.read()
    for r in reps:
        n = r[2] if len(r) > 2 else 1
        assert s.count(r[0]) == n, (name, s.count(r[0]), r[0])
        s = s.replace(r[0], r[1])
    with open(path, "w", encoding="latin-1") as f:
        f.write(s)


def cut(name, start, end, new):
    """Replaces everything from start up to (not including) end"""
    path = os.path.join(CP, name)
    with open(path, encoding="latin-1") as f:
        s = f.read()
    assert s.count(start) == 1, (name, start)
    a = s.index(start)
    with open(path, "w", encoding="latin-1") as f:
        f.write(s[:a] + new + s[s.index(end, a):])


P = "gnu/java/security/provider/"
for f in ("DSAKeyFactory", "DSAKeyPairGenerator", "DSAParameterGenerator", "DSAParameters", "DSASignature",
          "EncodedKeyFactory", "Gnu", "GnuDHPublicKey", "GnuDSAPrivateKey", "GnuDSAPublicKey", "GnuRSAPrivateKey",
          "GnuRSAPublicKey", "MD2withRSA", "MD4withRSA", "MD5", "MD5withRSA", "RSA", "RSAKeyFactory", "SHA1PRNG",
          "SHA1withRSA"):
    os.remove(os.path.join(CP, P + f + ".java"))
os.remove(os.path.join(CP, "gnu/java/security/util/Prime.java"))

J = "java/security/"

# --- KeyPairGenerator ---
# genKeyPair() always made keys for DSA; a generator without
# initialize(int, SecureRandom) called itself for ever
cut(J + "KeyPairGenerator.java", "    try\n      {\n        return getInstance(\"DSA\", \"GNU\")", "  }\n\n",
    "    return generateKeyPair();\n")
patch(J + "KeyPairGenerator.java", [
    ("    return genKeyPair();\n", "    return null;\n"),
    ("    initialize(keysize, random);\n", '    throw new InvalidParameterException("initialize() is not implemented");\n'),
    ("    result.provider = provider;\n",
     "    if (result == null)\n      throw new NoSuchAlgorithmException(algorithm);\n    result.provider = provider;\n"),
])

# --- Signature ---
patch(J + "Signature.java", [
    ("offset + length < signature.length", "length > signature.length - offset"),
    ("    state = VERIFY;\n    if (certificate.getType().equals(\"X509\"))",
     "    if (certificate instanceof X509Certificate)"),
    # Only if the certificate insists on it
    ("        if (array != null && array[0] == false)\n",
     "        java.util.Set critical = cert.getCriticalExtensionOIDs();\n"
     "        if (array != null && array[0] == false && critical != null && critical.contains(\"2.5.29.15\"))\n"),
    ("    state = VERIFY;\n    engineInitVerify(publicKey);\n", "    engineInitVerify(publicKey);\n    state = VERIFY;\n"),
    ("    state = SIGN;\n    engineInitSign(privateKey);\n", "    engineInitSign(privateKey);\n    state = SIGN;\n"),
    ("    state = SIGN;\n    engineInitSign(privateKey, random);\n", "    engineInitSign(privateKey, random);\n    state = SIGN;\n"),
    ("      throw new SignatureException();\n", '      throw new SignatureException("object not initialized properly");\n', 6),
])
# (it copied the wrong way round)
patch(J + "SignatureSpi.java", [("System.arraycopy(outbuf, offset, tmp, 0, tmp.length)", "System.arraycopy(tmp, 0, outbuf, offset, tmp.length)")])
# What it did not pass on
patch(J + "DummySignature.java", [
    ("  protected void engineUpdate(byte b) throws SignatureException\n", """  protected void engineInitSign(PrivateKey privateKey, SecureRandom random)
    throws InvalidKeyException
  {
    sigSpi.engineInitSign(privateKey, random);
  }

  protected int engineSign(byte[] outbuf, int offset, int len)
    throws SignatureException
  {
    return sigSpi.engineSign(outbuf, offset, len);
  }

  protected boolean engineVerify(byte[] sigBytes, int offset, int length)
    throws SignatureException
  {
    return sigSpi.engineVerify(sigBytes, offset, length);
  }

  protected void engineSetParameter(java.security.spec.AlgorithmParameterSpec params)
    throws InvalidAlgorithmParameterException
  {
    sigSpi.engineSetParameter(params);
  }

  protected AlgorithmParameters engineGetParameters()
  {
    return sigSpi.engineGetParameters();
  }

  protected void engineUpdate(byte b) throws SignatureException
"""),
])

# --- MessageDigest ---
# (toString() showed numbers instead of digits)
patch(J + "MessageDigest.java", [
    ("buf.append(high > 9 ? ('a' - 10) + high : '0' + high)", "buf.append(Character.forDigit(high, 16))"),
    ("buf.append(low > 9 ? ('a' - 10) + low : '0' + low)", "buf.append(Character.forDigit(low, 16))"),
])

# --- SecureRandom ---
# Without a seed of the program the numbers were always those of
# new Random(0). The own class is in extra.zip, so only its name is here.
cut(J + "SecureRandom.java", "    Provider[] p = Security.getProviders();\n\n    //Format of Key", "  }\n\n  /**\n     A constructor", """    Provider[] p = Security.getProviders();
    for (int i = 0; i < p.length; i++)
      for (Enumeration e = p[i].propertyNames(); e.hasMoreElements();)
        {
          String key = (String) e.nextElement();
          if (! key.regionMatches(true, 0, "SecureRandom.", 0, 13) || key.indexOf(' ') >= 0)
            continue;
          String name = p[i].getProperty(key);
          // That one is for getInstance(): it starts with the seed of the program
          if (name.equals("de.jamiga.crypto.Random"))
            name = "de.jamiga.crypto.Random$Seeded";
          try
            {
              ClassLoader loader = p[i].getClass().getClassLoader();
              secureRandomSpi = (SecureRandomSpi) (loader == null ? Class.forName(name)
                                                   : loader.loadClass(name)).newInstance();
              provider = p[i];
              return;
            }
          catch (Exception x)
            {
              // the next one
            }
        }
    throw new ProviderException("No provider has random numbers");
""")
cut(J + "SecureRandom.java", "    byte[] tmp = new byte[numBits / 8", "  }\n", """    byte[] tmp = new byte[(numBits + 7) / 8];
    nextBytes(tmp);
    int ret = 0;
    for (int i = 0; i < tmp.length; i++)
      ret = (ret << 8) + (tmp[i] & 0xFF);
    return ret >>> 8 * tmp.length - numBits;
""")
cut(J + "SecureRandom.java", "    byte[] tmp = new byte[numBytes];\n", "  }\n", "    return new SecureRandom().generateSeed(numBytes);\n")

# (the number of setSeed(long) begins with its lowest byte, as in the JDK)
cut(J + "SecureRandom.java", "        byte[] tmp = { (byte) (0xff & (seed >> 56)),", "        secureRandomSpi.engineSetSeed(tmp);\n", """        byte[] tmp = new byte[8];
        for (int i = 0; i < 8; i++)
          tmp[i] = (byte) (seed >> 8 * i);
""")

# --- certificates ---
X = "gnu/java/security/x509/X509Certificate.java"
patch(X, [
    ('        throw new CertificateException("signature not validated");\n',
     '        throw new SignatureException("Signature does not match.");\n'),
    ('    if (id.equals("1.2.840.113549.1.1.11"))\n',
     '    if (id.equals("1.2.840.113549.1.1.14"))\n      return "SHA224withRSA";\n'
     '    if (id.equals("2.16.840.1.101.3.4.3.1"))\n      return "SHA224withDSA";\n'
     '    if (id.equals("2.16.840.1.101.3.4.3.2"))\n      return "SHA256withDSA";\n'
     '    if (id.equals("1.2.840.113549.1.1.11"))\n'),
])
patch("gnu/java/security/provider/PKIXCertPathValidatorImpl.java", [
    ("new GnuDSAPublicKey(((DSAPublicKey) pubKey).getY(),\n                      dsa.getP(), dsa.getQ(), dsa.getG())",
     'java.security.KeyFactory.getInstance("DSA").generatePublic(\n                      new java.security.spec.DSAPublicKeySpec('
     '((DSAPublicKey) pubKey).getY(),\n                      dsa.getP(), dsa.getQ(), dsa.getG()))'),
])

# --- java.util.Date in certificates ---
# The seconds of a time with "Z" got lost, those after 2050 the minutes, too
patch("gnu/java/security/der/DERReader.java", [
    ("str.length()-2", "str.length()-1"),
    ("    Calendar calendar = Calendar.getInstance();\n", "    Calendar calendar = Calendar.getInstance();\n    calendar.clear();\n"),
    ("            if (date.length() == 12);\n", "            if (date.length() == 12)\n"),
])
# JAmiga has an own one (classpath/javax/security/auth/x500)
os.remove(os.path.join(CP, "javax/security/auth/x500/X500Principal.java"))
