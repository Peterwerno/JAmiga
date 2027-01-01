/*
 * Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
 * What the VM computes in C instead of Java (java17/fast.c): checksums and
 * the multiplication of large numbers. Also the file system jrt:/.
 * The output must be that of the JDK.
 */
import java.math.BigInteger;
import java.net.URI;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.security.*;
import java.util.*;
import javax.crypto.Mac;
import javax.crypto.spec.SecretKeySpec;

public class NumberTest {
  static String hex(byte[] b) { return HexFormat.of().formatHex(b); }

  public static void main(String[] args) throws Exception {
    Random r = new Random(17);
    byte[] data = new byte[20001];
    r.nextBytes(data);
    for (String name : new String[] { "MD5", "SHA-1", "SHA-224", "SHA-256", "SHA-384", "SHA-512", "SHA3-256" }) {
      MessageDigest m = MessageDigest.getInstance(name);
      System.out.println(name + " " + hex(m.digest()) + " " + hex(m.digest("Amiga".getBytes(StandardCharsets.US_ASCII))));
      for (int at = 0, n; at < data.length; at += n) m.update(data, at, n = Math.min(r.nextInt(700), data.length - at));
      MessageDigest copy = (MessageDigest)m.clone();
      copy.update(data, 1, 333);
      System.out.println(hex(m.digest()) + " " + hex(copy.digest()));
    }
    Mac mac = Mac.getInstance("HmacSHA256");
    mac.init(new SecretKeySpec(data, 0, 100, "x"));
    System.out.println(hex(mac.doFinal(data)));

    BigInteger sum = BigInteger.ZERO;
    for (int i = 0; i < 150; i++) {
      BigInteger x = new BigInteger(r.nextInt(3200), r), y = new BigInteger(r.nextInt(3200), r);
      if (r.nextBoolean()) x = x.negate();
      if (i % 10 == 0) x = BigInteger.ONE.shiftLeft(i * 20).subtract(BigInteger.ONE);	// (all bits set)
      sum = sum.multiply(BigInteger.valueOf(31)).mod(BigInteger.ONE.shiftLeft(4000)).add(x.multiply(y)).add(x.multiply(x)).add(y.pow(3));
    }
    System.out.println(sum.toString(36));
    BigInteger odd = new BigInteger(1024, r).setBit(0).setBit(1023), even = odd.clearBit(0);
    BigInteger base = new BigInteger(1000, r), power = new BigInteger(90, r);
    System.out.println(base.modPow(power, odd).toString(36) + " " + base.modPow(power, even).toString(36));
    System.out.println(BigInteger.valueOf(3).pow(5000).hashCode() + " " + new BigInteger("9".repeat(900)).multiply(base).toString().hashCode());

    FileSystem classes = FileSystems.getFileSystem(URI.create("jrt:/"));
    for (String name : new String[] { "/modules/java.base/java/lang/reflect", "/packages/java.util.logging" })
      try (var list = Files.list(classes.getPath(name))) { System.out.println(name + " " + list.map(Path::toString).sorted().toList()); }
    System.out.println(Files.exists(classes.getPath("/modules/java.base/java/lang/Nix.class")));
  }
}
