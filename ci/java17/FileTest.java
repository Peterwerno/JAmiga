/*
 * Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
 * Tests ZIP and JAR files, channels, java.nio.file and check sums.
 * The output must be that of the JDK.
 */
import java.io.*;
import java.nio.*;
import java.nio.channels.*;
import java.nio.charset.*;
import java.nio.file.*;
import java.nio.file.attribute.*;
import java.util.*;
import java.util.concurrent.Callable;
import java.util.jar.*;
import java.util.stream.*;
import java.util.zip.*;

public class FileTest {
  static void t(String name, Callable<?> c) {
    try { Object o = c.call(); System.out.println(name + ": " + (o instanceof byte[] a ? a.length + "/" + Arrays.hashCode(a) : o)); }
    catch (Throwable e) { System.out.println(name + " -> " + e); if(System.getProperty("st")!=null) e.printStackTrace(System.out); } 
  }
  static byte[] data(int n) { byte[] b = new byte[n]; Random r = new Random(5); for (int i = 0; i < n; i++) b[i] = (byte)(r.nextInt(100) < 70 ? "Amiga ".charAt(i % 6) : r.nextInt(40)); return b; }
  static byte[] deflate(byte[] in, int level, boolean nowrap, int strategy, int chunk) { Deflater d = new Deflater(level, nowrap); d.setStrategy(strategy); d.setInput(in); d.finish(); var o = new ByteArrayOutputStream(); byte[] b = new byte[chunk]; while (!d.finished()) o.write(b, 0, d.deflate(b)); d.end(); return o.toByteArray(); }
  static byte[] inflate(byte[] in, boolean nowrap, int chunk) throws Exception { Inflater d = new Inflater(nowrap); var o = new ByteArrayOutputStream(); byte[] b = new byte[chunk]; int at = 0; while (!d.finished()) { if (d.needsInput()) { int n = Math.min(chunk, in.length - at); if (n == 0) return null; d.setInput(in, at, n); at += n; } o.write(b, 0, d.inflate(b)); } d.end(); return o.toByteArray(); }
  static void delete(Path p) throws IOException { if (Files.exists(p)) try (var s = Files.walk(p)) { for (var x : s.sorted(Comparator.reverseOrder()).toList()) Files.delete(x); } }
  public static void main(String[] args) throws Exception {
    byte[] big = data(100000);
    for (int level : new int[] { 1, 6, 9, 0 }) t("deflate " + level, () -> { byte[] z = deflate(big, level, level == 9, 0, 777); return z.length + " " + Arrays.hashCode(z) + " " + Arrays.equals(big, inflate(z, level == 9, 1000)); });
    t("huffman", () -> deflate(big, 6, false, Deflater.HUFFMAN_ONLY, 5000));
    t("filtered", () -> deflate(big, 6, false, Deflater.FILTERED, 5000));
    t("dict", () -> { Deflater d = new Deflater(); d.setDictionary("Amiga Workbench".getBytes()); d.setInput("Amiga Workbench Amiga".getBytes()); d.finish(); byte[] b = new byte[100]; int n = d.deflate(b); Inflater i = new Inflater(); i.setInput(b, 0, n); byte[] o = new byte[100]; int k = i.inflate(o); boolean need = i.needsDictionary(); i.setDictionary("Amiga Workbench".getBytes()); k = i.inflate(o); return n + " " + need + " " + new String(o, 0, k) + " " + i.getAdler() + " " + i.getTotalIn(); });
    t("direct", () -> { ByteBuffer in = ByteBuffer.allocateDirect(1000), out = ByteBuffer.allocateDirect(1000); in.put(big, 0, 1000).flip(); Deflater d = new Deflater(); d.setInput(in); d.finish(); int n = d.deflate(out); out.flip(); Inflater i = new Inflater(); i.setInput(out); ByteBuffer back = ByteBuffer.allocateDirect(1000); int k = i.inflate(back); back.flip(); in.flip(); CRC32 c = new CRC32(); c.update(back); return n + " " + k + " " + Long.toHexString(c.getValue()); });
    t("params", () -> { Deflater d = new Deflater(9); d.setInput(big, 0, 50000); var o = new ByteArrayOutputStream(); byte[] b = new byte[4000]; int n; while ((n = d.deflate(b)) > 0) o.write(b, 0, n); d.setLevel(1); d.setInput(big, 50000, 50000); d.finish(); while (!d.finished()) o.write(b, 0, d.deflate(b)); return Arrays.equals(big, inflate(o.toByteArray(), false, 5000)) + " " + o.size(); });
    t("sync", () -> { Deflater d = new Deflater(); d.setInput(big, 0, 5000); byte[] b = new byte[9000]; int n = d.deflate(b, 0, 9000, Deflater.SYNC_FLUSH); int m = d.deflate(b, n, 9000 - n, Deflater.FULL_FLUSH); return n + " " + m + " " + Arrays.hashCode(b); });
    t("damaged", () -> inflate(new byte[] { 0x78, (byte)0x9C, 7, 7, 7, 7, 7 }, false, 100));
    t("header", () -> inflate(new byte[] { 1, 2, 3, 4 }, false, 100));
    t("closed", () -> { Inflater i = new Inflater(); i.end(); return i.inflate(new byte[4]); });
    t("crc", () -> { CRC32 c = new CRC32(); c.update(big); c.update(7); Adler32 a = new Adler32(); a.update(big); a.update(9); CRC32C d = new CRC32C(); d.update(big); return c.getValue() + " " + a.getValue() + " " + d.getValue(); });
    t("gzip", () -> { var o = new ByteArrayOutputStream(); try (var g = new GZIPOutputStream(o)) { g.write(big); } byte[] z = o.toByteArray(); return z.length + " " + Arrays.equals(new GZIPInputStream(new ByteArrayInputStream(z)).readAllBytes(), big); });

    Path dir = Path.of(args.length > 0 ? args[0] : ".", "jniotest"), f = dir.resolve("a.txt"), g = dir.resolve("b.txt");
    delete(dir);
    t("mkdir", () -> Files.isDirectory(Files.createDirectories(dir.resolve("x/y/z"))));
    t("mkdir2", () -> Files.createDirectory(dir.resolve("x")).getFileName());
    t("write", () -> { Files.writeString(f, "Zeile 1\nZeile 2\n"); Files.writeString(f, "Zeile 3\n", StandardOpenOption.APPEND); return Files.readAllLines(f) + " " + Files.size(f); });
    t("missing", () -> Files.readString(dir.resolve("nix")));
    t("createnew", () -> Files.createFile(f));
    t("lines", () -> { try (var s = Files.lines(f)) { return s.map(String::length).collect(Collectors.toList()); } });
    t("copy", () -> Files.copy(f, g).getFileName() + " " + Files.readString(g).length());
    t("copy2", () -> Files.copy(f, g).getFileName());
    t("copy3", () -> Files.copy(f, g, StandardCopyOption.REPLACE_EXISTING, StandardCopyOption.COPY_ATTRIBUTES).getFileName() + " " + (Files.getLastModifiedTime(f).toMillis() / 1000 == Files.getLastModifiedTime(g).toMillis() / 1000));
    t("copy4", () -> { Thread.sleep(1100); Files.copy(f, g, StandardCopyOption.REPLACE_EXISTING, StandardCopyOption.COPY_ATTRIBUTES); return Files.getLastModifiedTime(f).toMillis() / 1000 == Files.getLastModifiedTime(g).toMillis() / 1000; });
    t("move", () -> Files.move(g, dir.resolve("x/c.txt")).getFileName() + " " + Files.exists(g) + Files.notExists(g));
    t("move2", () -> { Files.writeString(g, "neu"); return Files.move(g, dir.resolve("x/c.txt"), StandardCopyOption.ATOMIC_MOVE).getFileName() + Files.readString(dir.resolve("x/c.txt")); });
    t("move3", () -> { Files.writeString(g, "neu"); return Files.move(g, dir.resolve("x/c.txt")); });
    t("notempty", () -> { Files.delete(dir.resolve("x")); return "?"; });
    t("deletemissing", () -> { boolean b = Files.deleteIfExists(dir.resolve("nix")); Files.delete(dir.resolve("nix")); return b; });
    t("list", () -> { try (var s = Files.list(dir)) { return s.map(p -> p.getFileName().toString()).sorted().toList(); } });
    t("walk", () -> { try (var s = Files.walk(dir)) { return s.map(p -> dir.relativize(p).toString()).sorted().toList(); } });
    t("glob", () -> { try (var s = Files.newDirectoryStream(dir, "*.{txt,java}")) { var l = new TreeSet<String>(); for (var p : s) l.add(p.getFileName().toString()); return l; } });
    t("attrs", () -> { var a = Files.readAttributes(f, BasicFileAttributes.class); return a.isRegularFile() + " " + a.isDirectory() + a.isSymbolicLink() + a.size() + " " + (Math.abs(a.lastModifiedTime().toMillis() - System.currentTimeMillis()) < 100000); });
    t("times", () -> { Files.setLastModifiedTime(f, FileTime.fromMillis(1000000000000L)); return Files.getLastModifiedTime(f) + " " + f.toFile().lastModified(); });
    t("same", () -> Files.isSameFile(f, dir.resolve("x/../a.txt")) + " " + Files.isSameFile(f, dir.resolve("b.txt")));
    t("paths", () -> Path.of("a/./b/../c").normalize() + " " + Path.of("a/b").relativize(Path.of("a/c/d")) + " " + Path.of("/x/y").startsWith("/x") + Path.of("a").toAbsolutePath().isAbsolute());
    t("real", () -> dir.resolve("x/../a.txt").toRealPath().endsWith("jniotest/a.txt"));
    t("temp", () -> { Path p = Files.createTempFile(dir, "t", ".tmp"); Files.write(p, new byte[300]); return Files.size(p); });
    t("deleteonclose", () -> { Path p = dir.resolve("weg"); try (var o = Files.newOutputStream(p, StandardOpenOption.CREATE, StandardOpenOption.DELETE_ON_CLOSE)) { o.write(65); } return Files.exists(p); });
    t("channel", () -> { try (var c = FileChannel.open(dir.resolve("ch"), StandardOpenOption.CREATE, StandardOpenOption.READ, StandardOpenOption.WRITE)) {
        c.write(ByteBuffer.wrap("Hallo Amiga".getBytes())); c.position(20); c.write(ByteBuffer.wrap("!".getBytes())); c.write(ByteBuffer.wrap("J".getBytes()), 6);
        ByteBuffer b = ByteBuffer.allocate(30); int n = c.read(b, 0); long p = c.position(); c.truncate(9); return n + " " + p + " " + new String(b.array(), 0, 11) + b.get(15) + " " + c.size() + " " + c.position() + " " + c.read(b); } });
    t("scatter", () -> { try (var c = FileChannel.open(dir.resolve("ch"), StandardOpenOption.READ, StandardOpenOption.WRITE)) { ByteBuffer[] b = { ByteBuffer.allocate(4), ByteBuffer.allocate(20) }; long n = c.read(b); c.position(0); long m = c.write(new ByteBuffer[] { ByteBuffer.wrap("ab".getBytes()), ByteBuffer.wrap("cd".getBytes()) }); return n + " " + new String(b[1].array(), 0, 5) + m + Files.readString(dir.resolve("ch")); } });
    t("map", () -> { try (var c = FileChannel.open(dir.resolve("ch"), StandardOpenOption.READ, StandardOpenOption.WRITE)) { var m = c.map(FileChannel.MapMode.READ_WRITE, 2, 10); char x = (char)m.get(0); m.put(1, (byte)'Z'); m.force(); return x + " " + c.size() + Files.readString(dir.resolve("ch")).substring(0, 5); } });
    t("mapro", () -> { try (var c = FileChannel.open(f)) { var m = c.map(FileChannel.MapMode.READ_ONLY, 0, c.size()); return StandardCharsets.UTF_8.decode(m).toString().length(); } });
    t("transfer", () -> { try (var c = FileChannel.open(f); var o = FileChannel.open(dir.resolve("tr"), StandardOpenOption.CREATE, StandardOpenOption.WRITE)) { long n = c.transferTo(3, 1000, o); long m = o.transferFrom(c, o.size(), 5); return n + " " + m + " " + o.size(); } });
    t("lock", () -> { try (var c = FileChannel.open(f, StandardOpenOption.WRITE); var l = c.lock()) { return l.isValid() + " " + l.isShared(); } });
    t("raf", () -> { try (var r = new RandomAccessFile(dir.resolve("raf").toFile(), "rw")) { r.seek(5); r.writeInt(77); r.seek(0); byte[] b = new byte[9]; r.readFully(b); r.setLength(12); return Arrays.toString(b) + r.length() + " " + r.getFilePointer() + " " + r.getChannel().size(); } });
    // For reading only: the VM reads ahead and goes to other places as late as possible
    t("places", () -> { Path p = dir.resolve("viel"); byte[] all = new byte[90000]; new Random(3).nextBytes(all); Files.write(p, all); Random x = new Random(4); int wrong = 0;
        try (var r = new RandomAccessFile(p.toFile(), "r"); var c = FileChannel.open(p)) { for (int i = 0; i < 400; i++) {
            int at = x.nextInt(4) == 0 ? x.nextInt(all.length) : Math.min(all.length, (int)r.getFilePointer() + x.nextInt(200)), n = x.nextInt(8) == 0 ? x.nextInt(20000) : x.nextInt(300); byte[] b = new byte[n]; r.seek(at);
            int got = r.read(b), want = n == 0 ? 0 : at == all.length ? -1 : Math.min(n, all.length - at); if (got != want || want > 0 && !Arrays.equals(b, 0, want, all, at, at + want) || r.getFilePointer() != at + Math.max(0, want)) wrong++;
            ByteBuffer d = ByteBuffer.allocateDirect(50); int from = x.nextInt(all.length - 50); c.read(d, from); d.flip(); for (int k = 0; d.hasRemaining(); k++) if (d.get() != all[from + k]) wrong++; }
            r.seek(100000); return wrong + " " + r.read() + " " + r.getFilePointer() + " " + r.length() + " " + c.position() + " " + c.size() + " " + c.read(ByteBuffer.allocate(4), 90000) + " " + r.skipBytes(7); } });
    t("fresh", () -> { Path p = dir.resolve("neu"); Files.write(p, new byte[1000]); try (var r = new RandomAccessFile(p.toFile(), "r"); var w = new RandomAccessFile(p.toFile(), "rw")) {
        r.seek(10); int a = r.read(); w.seek(11); w.write(7); int b = r.read(); w.seek(900); w.write(8); r.seek(900); int c = r.read(); r.seek(10); w.seek(10); w.write(9); return a + " " + b + " " + c + " " + r.read() + " " + r.read(); } });
    t("available", () -> { try (var i = new FileInputStream(dir.resolve("viel").toFile())) { i.read(); long s = i.skip(5000); int n = i.available(); i.getChannel().position(89990); return s + " " + n + " " + i.available() + " " + i.readAllBytes().length + " " + i.available() + " " + i.read(); } });
    t("streams", () -> { try (var w = Files.newBufferedWriter(g)) { for (int i = 0; i < 2000; i++) w.write("Zeile " + i + "\n"); } try (var r = Files.newBufferedReader(g)) { return r.lines().filter(s -> s.endsWith("7")).count(); } });
    t("mismatch", () -> Files.mismatch(f, g));
    t("dirread", () -> Files.readAllBytes(dir));

    Path jar = dir.resolve("t.jar");
    t("jar", () -> { Manifest m = new Manifest(); m.getMainAttributes().put(Attributes.Name.MANIFEST_VERSION, "1.0"); m.getMainAttributes().put(new Attributes.Name("Farbe"), "blau");
        try (var o = new JarOutputStream(Files.newOutputStream(jar), m)) { o.putNextEntry(new JarEntry("dir/eins.txt")); o.write(big); o.closeEntry(); o.putNextEntry(new JarEntry("zwei.txt")); o.write("zwei".getBytes()); o.closeEntry(); }
        try (var j = new JarFile(jar.toFile())) { return j.size() + " " + j.getManifest().getMainAttributes().getValue("Farbe") + " " + j.stream().map(ZipEntry::getName).toList() + Arrays.equals(big, j.getInputStream(j.getEntry("dir/eins.txt")).readAllBytes()) + " " + j.getEntry("nix"); } });
    t("zipstream", () -> { var l = new ArrayList<String>(); try (var z = new ZipInputStream(new BufferedInputStream(Files.newInputStream(jar)))) { ZipEntry e; while ((e = z.getNextEntry()) != null) l.add(e.getName() + z.readAllBytes().length); } return l; });
    t("jarurl", () -> { try (var l = new java.net.URLClassLoader(new java.net.URL[] { jar.toUri().toURL() })) { return new String(l.getResourceAsStream("zwei.txt").readAllBytes()) + " " + (l.getResource("nix") == null); } });
    t("jarurl2", () -> { var u = new java.net.URL("jar:" + jar.toUri() + "!/zwei.txt"); var c = u.openConnection(); c.setUseCaches(false); try (var i = c.getInputStream()) { return new String(i.readAllBytes()) + c.getContentLength(); } });
    t("notzip", () -> new ZipFile(f.toFile()));
    t("service", () -> ServiceLoader.load(java.nio.file.spi.FileSystemProvider.class).stream().count() >= 0);
    // (the XSLT of the JDK makes an address of the path and looks for it again)
    t("transform", () -> { Path x = dir.resolve("a.xml"), y = dir.resolve("a.xsl"), z = dir.resolve("a.txt"); Files.writeString(x, "<a><b>eins</b><b>zwei</b></a>");
        Files.writeString(y, "<xsl:stylesheet version='1.0' xmlns:xsl='http://www.w3.org/1999/XSL/Transform'><xsl:output method='text'/><xsl:template match='/'><xsl:for-each select='//b'>[<xsl:value-of select='.'/>]</xsl:for-each></xsl:template></xsl:stylesheet>");
        javax.xml.transform.TransformerFactory.newInstance().newTransformer(new javax.xml.transform.stream.StreamSource(y.toFile())).transform(new javax.xml.transform.stream.StreamSource(x.toFile()), new javax.xml.transform.stream.StreamResult(z.toFile()));
        return Files.readString(z); });
    t("file", () -> { File x = dir.resolve("x").toFile(); return x.listFiles().length + " " + x.toPath().equals(dir.resolve("x")) + " " + x.canWrite(); });
    delete(dir);
    t("gone", () -> Files.exists(dir));
  }
}
