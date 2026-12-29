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

package gnu.java.security.provider;

import java.security.Provider;

/**
 * The algorithms of JAmiga: those of de.jamiga.crypto, and certificates by
 * GNU Classpath. The classes are only names here, so that none is loaded
 * before a program needs it.
 */
public final class Gnu extends Provider
{
  private static final long serialVersionUID = 1L;

  private String type;

  public Gnu()
  {
    super("GNU", 1.0, "GNU provider v1.0 with the ciphers, digests, signatures and keystores of JAmiga");
    type = "MessageDigest";
    add("SHA", "Digest$SHA1", new String[] { "SHA1", "SHA-1", "1.3.14.3.2.26" });
    add("MD5", "Digest$MD5", null);
    add("MD2", "Digest$MD2", null);
    add("MD4", "Digest$MD4", null);
    add("SHA-224", "Digest$SHA224", new String[] { "SHA224", "2.16.840.1.101.3.4.2.4" });
    add("SHA-256", "Digest$SHA256", new String[] { "SHA256", "2.16.840.1.101.3.4.2.1" });
    add("SHA-384", "Digest$SHA384", new String[] { "SHA384", "2.16.840.1.101.3.4.2.2" });
    add("SHA-512", "Digest$SHA512", new String[] { "SHA512", "2.16.840.1.101.3.4.2.3" });
    type = "Signature";
    add("SHA1withDSA", "Signatures$Sha1Dsa", new String[] { "DSS", "DSA", "SHAwithDSA", "DSAwithSHA1",
        "DSAwithSHA", "SHA/DSA", "SHA-1/DSA", "SHA1/DSA", "OID.1.2.840.10040.4.3", "1.2.840.10040.4.3",
        "1.3.14.3.2.13", "1.3.14.3.2.27" });
    add("SHA224withDSA", "Signatures$Sha224Dsa", new String[] { "2.16.840.1.101.3.4.3.1" });
    add("SHA256withDSA", "Signatures$Sha256Dsa", new String[] { "2.16.840.1.101.3.4.3.2" });
    add("MD2withRSA", "Signatures$Md2Rsa", new String[] { "md2WithRSAEncryption",
        "OID.1.2.840.113549.1.1.2", "1.2.840.113549.1.1.2" });
    add("MD4withRSA", "Signatures$Md4Rsa", new String[] { "md4WithRSAEncryption",
        "OID.1.2.840.113549.1.1.3", "1.2.840.113549.1.1.3" });
    add("MD5withRSA", "Signatures$Md5Rsa", new String[] { "md5WithRSAEncryption",
        "OID.1.2.840.113549.1.1.4", "1.2.840.113549.1.1.4" });
    add("SHA1withRSA", "Signatures$Sha1Rsa", new String[] { "sha-1WithRSAEncryption",
        "OID.1.2.840.113549.1.1.5", "1.2.840.113549.1.1.5", "SHAwithRSA", "1.3.14.3.2.29" });
    add("SHA224withRSA", "Signatures$Sha224Rsa", new String[] { "sha224WithRSAEncryption",
        "OID.1.2.840.113549.1.1.14", "1.2.840.113549.1.1.14" });
    add("SHA256withRSA", "Signatures$Sha256Rsa", new String[] { "sha256WithRSAEncryption",
        "OID.1.2.840.113549.1.1.11", "1.2.840.113549.1.1.11" });
    add("SHA384withRSA", "Signatures$Sha384Rsa", new String[] { "sha384WithRSAEncryption",
        "OID.1.2.840.113549.1.1.12", "1.2.840.113549.1.1.12" });
    add("SHA512withRSA", "Signatures$Sha512Rsa", new String[] { "sha512WithRSAEncryption",
        "OID.1.2.840.113549.1.1.13", "1.2.840.113549.1.1.13" });
    type = "KeyPairGenerator";
    add("DSA", "Pairs$Dsa", new String[] { "OID.1.2.840.10040.4.1", "1.2.840.10040.4.1", "1.3.14.3.2.12" });
    add("RSA", "Pairs$Rsa", new String[] { "OID.1.2.840.113549.1.1.1", "1.2.840.113549.1.1.1" });
    add("DH", "Pairs$Dh", new String[] { "DiffieHellman", "OID.1.2.840.113549.1.3.1", "1.2.840.113549.1.3.1" });
    type = "KeyFactory";
    add("DSA", "Keys$Dsa", new String[] { "OID.1.2.840.10040.4.1", "1.2.840.10040.4.1", "1.3.14.3.2.12" });
    add("RSA", "Keys$Rsa", new String[] { "OID.1.2.840.113549.1.1.1", "1.2.840.113549.1.1.1" });
    add("DH", "Keys$Dh", new String[] { "DiffieHellman", "OID.1.2.840.113549.1.3.1", "1.2.840.113549.1.3.1" });
    add("Encoded", "Keys$Any", new String[] { "X.509", "X509", "PKCS#8", "PKCS8" });
    type = "AlgorithmParameterGenerator";
    add("DSA", "Generated$Dsa", null);
    add("DH", "Generated$Dh", new String[] { "DiffieHellman" });
    type = "AlgorithmParameters";
    add("DSA", "Params$Dsa", new String[] { "DSS", "SHAwithDSA", "OID.1.2.840.10040.4.3",
        "1.2.840.10040.4.3", "1.2.840.10040.4.1" });
    add("DH", "Params$Dh", new String[] { "DiffieHellman", "OID.1.2.840.113549.1.3.1", "1.2.840.113549.1.3.1" });
    add("AES", "Params$Iv16", null);
    add("DES", "Params$Iv8", null);
    add("DESede", "Params$Iv8", new String[] { "TripleDES" });
    add("Blowfish", "Params$Iv8", null);
    add("RC2", "Params$Rc2", null);
    add("PBE", "Params$Pbe", null);
    add("PBEWithMD5AndDES", "Params$Pbe", new String[] { "OID.1.2.840.113549.1.5.3", "1.2.840.113549.1.5.3" });
    add("PBEWithMD5AndTripleDES", "Params$Pbe", null);
    add("PBEWithSHA1AndDESede", "Params$Pbe", new String[] { "OID.1.2.840.113549.1.12.1.3",
        "1.2.840.113549.1.12.1.3" });
    add("PBEWithSHA1AndRC2_40", "Params$Pbe", new String[] { "OID.1.2.840.113549.1.12.1.6",
        "1.2.840.113549.1.12.1.6" });
    type = "SecureRandom";
    add("SHA1PRNG", "Random", null);
    type = "Cipher";
    add("AES", "BlockCipher$Aes", new String[] { "Rijndael" });
    add("DES", "BlockCipher$Des", null);
    add("DESede", "BlockCipher$DesEde", new String[] { "TripleDES" });
    add("Blowfish", "BlockCipher$Blowfish", null);
    add("RC2", "BlockCipher$Rc2", null);
    add("ARCFOUR", "StreamCipher", new String[] { "RC4" });
    add("RSA", "RsaCipher", null);
    add("PBEWithMD5AndDES", "PbeCipher$Md5Des", new String[] { "OID.1.2.840.113549.1.5.3",
        "1.2.840.113549.1.5.3" });
    add("PBEWithMD5AndTripleDES", "PbeCipher$Md5DesEde", null);
    add("PBEWithSHA1AndDESede", "PbeCipher$Sha1DesEde", new String[] { "OID.1.2.840.113549.1.12.1.3",
        "1.2.840.113549.1.12.1.3" });
    add("PBEWithSHA1AndRC2_40", "PbeCipher$Sha1Rc2", new String[] { "OID.1.2.840.113549.1.12.1.6",
        "1.2.840.113549.1.12.1.6" });
    type = "SecretKeyFactory";
    add("DES", "Secrets$DesFactory", null);
    add("DESede", "Secrets$DesEdeFactory", new String[] { "TripleDES" });
    add("PBEWithMD5AndDES", "Secrets$PbeMd5Des", new String[] { "OID.1.2.840.113549.1.5.3",
        "1.2.840.113549.1.5.3", "PBE" });
    add("PBEWithMD5AndTripleDES", "Secrets$PbeMd5DesEde", null);
    add("PBEWithSHA1AndDESede", "Secrets$PbeSha1DesEde", new String[] { "OID.1.2.840.113549.1.12.1.3",
        "1.2.840.113549.1.12.1.3" });
    add("PBEWithSHA1AndRC2_40", "Secrets$PbeSha1Rc2", new String[] { "OID.1.2.840.113549.1.12.1.6",
        "1.2.840.113549.1.12.1.6" });
    add("PBKDF2WithHmacSHA1", "Secrets$DerivedSha1", null);
    add("PBKDF2WithHmacSHA256", "Secrets$DerivedSha256", null);
    add("PBKDF2WithHmacSHA512", "Secrets$DerivedSha512", null);
    type = "KeyGenerator";
    add("AES", "Secrets$Aes", new String[] { "Rijndael" });
    add("DES", "Secrets$Des", null);
    add("DESede", "Secrets$DesEde", new String[] { "TripleDES" });
    add("Blowfish", "Secrets$Blowfish", null);
    add("RC2", "Secrets$Rc2", null);
    add("ARCFOUR", "Secrets$Rc4", new String[] { "RC4" });
    add("HmacMD5", "Secrets$HmacMd5", null);
    add("HmacSHA1", "Secrets$HmacSha1", null);
    add("HmacSHA224", "Secrets$HmacSha224", null);
    add("HmacSHA256", "Secrets$HmacSha256", null);
    add("HmacSHA384", "Secrets$HmacSha384", null);
    add("HmacSHA512", "Secrets$HmacSha512", null);
    type = "Mac";
    add("HmacMD5", "Hmac$MD5", null);
    add("HmacSHA1", "Hmac$SHA1", null);
    add("HmacSHA224", "Hmac$SHA224", null);
    add("HmacSHA256", "Hmac$SHA256", null);
    add("HmacSHA384", "Hmac$SHA384", null);
    add("HmacSHA512", "Hmac$SHA512", null);
    add("HmacPBESHA1", "Hmac$PBESHA1", null);
    type = "KeyAgreement";
    add("DH", "Agreement", new String[] { "DiffieHellman" });
    type = "KeyStore";
    add("JKS", "SunStore$Jks", null);
    add("JCEKS", "SunStore$Jceks", null);
    add("PKCS12", "Pkcs12", null);
    type = "CertificateFactory";
    add("X509", "gnu.java.security.provider.X509CertificateFactory", new String[] { "X.509" });
    type = "CertPathValidator";
    add("PKIX", "gnu.java.security.provider.PKIXCertPathValidatorImpl", null);
    type = "CertStore";
    add("Collection", "gnu.java.security.provider.CollectionCertStoreImpl", null);

    // https
    String[] names = { "TLS", "TLSv1", "TLSv1.1", "TLSv1.2", "SSL", "SSLv3", "Default" };
    type = "SSLContext";
    for (int i = 0; i < names.length; i++)
      add(names[i], "de.jamiga.ssl.TlsContext", null);
    names = new String[] { "SunX509", "X509", "X.509" };
    type = "TrustManagerFactory";
    add("PKIX", "de.jamiga.ssl.ManagerFactory", names);
    type = "KeyManagerFactory";
    add("PKIX", "de.jamiga.ssl.ManagerFactory$Keys", names);
  }

  private void add(String name, String implementation, String[] aliases)
  {
    put(type + "." + name, implementation.indexOf('.') > 0 ? implementation : "de.jamiga.crypto." + implementation);
    for (int i = 0; aliases != null && i < aliases.length; i++)
      put("Alg.Alias." + type + "." + aliases[i], name);
  }
}
