import java.io.*;
import java.net.*;
import java.util.*;
import java.util.jar.*;
import java.util.zip.*;

/**
 * Tests programs in a normal, compressed JAR: the class itself and its
 * resources come from there, and java.util.zip and URLClassLoader read the
 * same file. Must print the same as with the JDK.
 *
 *   jar cfe jartest.jar JarTest JarTest*.class big.txt empty.txt
 *   java -jar jartest.jar jartest.jar
 */
public class JarTest
{
  /** Loaded only when it is used, from the JAR */
  static class Part
  {
    public String toString()
    {
      return "part of the JAR";
    }
  }

  static String sum(InputStream in) throws IOException
  {
    if (in == null)
      return "missing";
    CRC32 crc = new CRC32();
    byte[] buf = new byte[3000];
    int n, all = 0;
    while ((n = in.read(buf)) > 0)
      {
        crc.update(buf, 0, n);
        all += n;
      }
    in.close();
    return all + " bytes, CRC " + Long.toHexString(crc.getValue());
  }

  public static void main(String[] args) throws Exception
  {
    System.out.println(new Part());
    System.out.println("big: " + sum(JarTest.class.getResourceAsStream("/big.txt")));
    System.out.println("big again: " + sum(JarTest.class.getClassLoader().getResourceAsStream("big.txt")));
    System.out.println("empty: " + sum(JarTest.class.getResourceAsStream("empty.txt")));
    System.out.println("none: " + sum(JarTest.class.getResourceAsStream("none.txt")));

    JarFile jar = new JarFile(args[0]);
    System.out.println("Main-Class: " + jar.getManifest().getMainAttributes().getValue("Main-Class"));
    System.out.println("JarFile: " + sum(jar.getInputStream(jar.getEntry("big.txt"))));
    TreeSet names = new TreeSet();
    for (Enumeration e = jar.entries(); e.hasMoreElements();)
      names.add(((ZipEntry) e.nextElement()).getName());
    System.out.println(names);
    jar.close();

    // A JAR with a space in its name, as it is and as %20
    File space = new File("with space.jar");
    InputStream from = new FileInputStream(args[0]);
    OutputStream to = new FileOutputStream(space);
    byte[] buf = new byte[4000];
    for (int n; (n = from.read(buf)) > 0;)
      to.write(buf, 0, n);
    from.close();
    to.close();
    System.out.println("space: " + sum(new URL("jar:file:with space.jar!/big.txt").openStream()));
    System.out.println("%20: " + sum(new URL("jar:file:with%20space.jar!/big.txt").openStream()));
    space.deleteOnExit();

    ZipInputStream zip = new ZipInputStream(new FileInputStream(args[0]));
    for (ZipEntry e; (e = zip.getNextEntry()) != null;)
      if (e.getName().equals("big.txt"))
        System.out.println("ZipInputStream: found");
    zip.close();

    ByteArrayOutputStream out = new ByteArrayOutputStream();
    GZIPOutputStream gz = new GZIPOutputStream(out);
    byte[] text = "JAmiga JAmiga JAmiga JAmiga".getBytes();
    gz.write(text);
    gz.close();
    System.out.println("GZIP: " + sum(new GZIPInputStream(new ByteArrayInputStream(out.toByteArray()))));

    // Writes a JAR, reads it back; every value of a byte, also one by one
    File file = new File("jartest.tmp");
    FileOutputStream fos = new FileOutputStream(file);
    for (int i = 0; i < 256; i++)
      fos.write(i);
    fos.close();
    System.out.println("bytes: " + sum(new FileInputStream(file)));
    JarOutputStream jos = new JarOutputStream(new FileOutputStream(file), new Manifest());
    jos.putNextEntry(new JarEntry("a/text"));
    for (int i = 0; i < 100; i++)
      jos.write(text);
    jos.putNextEntry(new JarEntry("b"));
    jos.write(0);
    jos.close();
    jar = new JarFile(file);
    System.out.println("written: " + sum(jar.getInputStream(jar.getEntry("a/text")))
                       + ", " + sum(jar.getInputStream(jar.getEntry("b"))));
    jar.close();

    RandomAccessFile raf = new RandomAccessFile("jartest.tmp", "rw");
    raf.setLength(0);
    for (int i = 0; i < 100; i++)
      raf.writeInt(i);
    System.out.println("raf: " + raf.length() + " " + raf.getFilePointer());
    raf.seek(200);
    System.out.println("raf: " + raf.readInt() + " " + raf.getFilePointer());
    raf.writeInt(-1);
    System.out.println("raf: " + raf.readInt() + " " + raf.skipBytes(8) + " " + raf.readInt());
    raf.setLength(300);
    raf.seek(204);
    System.out.println("raf: " + raf.length() + " " + raf.readInt());
    raf.close();
    file.delete();

    // A second JAR that is not on the class path
    if (args.length > 1)
      {
        URLClassLoader loader = new URLClassLoader(new URL[] { new File(args[1]).toURL() });
        Class c = loader.loadClass("Plugin");
        System.out.println("URLClassLoader: " + c.newInstance());
        System.out.println("plugin.txt: " + sum(loader.getResourceAsStream("plugin.txt")));
      }
    System.out.println("done");
  }
}
