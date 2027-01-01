// Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
// Reads the Amiga's own pictures (IFF ILBM) in both ways of Java. The JDK
// cannot do that, it only prints what is right.
//   PictureTest FILE ...   prints size and check sum of the pixels instead
import java.awt.*;
import java.awt.image.*;
import java.io.*;
import java.nio.file.*;
import java.util.*;
import javax.imageio.*;

public class PictureTest {
  static final boolean AMIGA = System.getProperty("os.name").contains("Amiga") || System.getProperty("os.name").contains("MorphOS");

  static void chunk(DataOutputStream out, String name, byte[] data) throws IOException {
    out.writeBytes(name); out.writeInt(data.length); out.write(data);
    if ((data.length & 1) != 0) out.write(0);
  }

  /** planes: the values of the pixels; masking 1: the plane after them is the mask */
  static byte[] file(int w, int h, int depth, int planes, long[] values, int[] palette, int camg, boolean packed, int masking, int colour) throws IOException {
    var all = new ByteArrayOutputStream(); var out = new DataOutputStream(all); var b = new ByteArrayOutputStream(); var d = new DataOutputStream(b);
    d.writeShort(w); d.writeShort(h); d.writeInt(0); d.write(depth); d.write(masking); d.write(packed ? 1 : 0); d.write(0); d.writeShort(colour); d.writeShort(0x0A0B); d.writeShort(w); d.writeShort(h);
    chunk(out, "BMHD", b.toByteArray()); b.reset();
    chunk(out, "ANNO", "odd".getBytes());
    if (palette != null) { for (int c : palette) { b.write(c >> 16); b.write(c >> 8); b.write(c); } chunk(out, "CMAP", b.toByteArray()); b.reset(); }
    d.writeInt(camg); chunk(out, "CAMG", b.toByteArray()); b.reset();
    for (int y = 0; y < h; y++) for (int p = 0; p < planes; p++) {
      byte[] row = new byte[(w + 15) / 16 * 2];
      for (int x = 0; x < w; x++) if ((values[y * w + x] >> p & 1) != 0) row[x / 8] |= 128 >> x % 8;
      for (int i = 0, n; i < row.length; i += n) {
        n = 1;
        if (packed) { while (i + n < row.length && row[i + n] == row[i]) n++; if (n > 2) { b.write(1 - n); b.write(row[i]); continue; } n = Math.min(3, row.length - i); b.write(n - 1); }
        b.write(row, i, n);
      }
    }
    chunk(out, "BODY", b.toByteArray());
    byte[] body = all.toByteArray(); all.reset(); out.writeBytes("FORM"); out.writeInt(body.length + 4); out.writeBytes("ILBM"); out.write(body);
    return all.toByteArray();
  }

  static int[] io(byte[] file, int[] size) throws Exception {
    BufferedImage i = ImageIO.read(new ByteArrayInputStream(file));
    if (i == null) return null;
    size[0] = i.getWidth(); size[1] = i.getHeight();
    return i.getRGB(0, 0, size[0], size[1], null, 0, size[0]);
  }

  static int[] toolkit(byte[] file, int[] size) throws Exception {
    var g = new PixelGrabber(Toolkit.getDefaultToolkit().createImage(file), 0, 0, -1, -1, true);
    if (!g.grabPixels()) return null;
    size[0] = g.getWidth(); size[1] = g.getHeight();
    return (int[])g.getPixels();
  }

  static void t(String name, byte[] file, int w, int h, int[] want) {
    for (int way = 0; way < 2; way++) {
      String result = "true";
      if (AMIGA) try {
        int[] size = new int[2], got = way == 0 ? io(file, size) : toolkit(file, size);
        result = "" + (got != null && size[0] == w && size[1] == h && Arrays.equals(got, want));
      }
      catch (Throwable e) { result = e.toString(); }
      System.out.println(name + (way == 0 ? " ImageIO " : " Toolkit ") + result);
    }
  }

  public static void main(String[] args) throws Exception {
    System.setProperty("java.awt.headless", "true");
    for (String a : args) {
      int[] size = new int[2]; byte[] file = Files.readAllBytes(Path.of(a));
      for (int way = 0; way < 2; way++) { int[] p = way == 0 ? io(file, size) : toolkit(file, size); var c = new java.util.zip.CRC32(); for (int v : p) { c.update(v >> 24); c.update(v >> 16); c.update(v >> 8); c.update(v); } System.out.printf("%s %dx%d %08x%n", a, size[0], size[1], c.getValue()); }
    }
    if (args.length > 0) return;
    final int OPAQUE = 0xFF000000; int w = 37, h = 11, n = w * h; var r = new Random(5);
    int[] palette = new int[256]; for (int i = 0; i < 256; i++) palette[i] = r.nextInt(1 << 24);
    for (int depth : new int[] { 1, 5, 8, 24 }) for (boolean packed : new boolean[] { false, true }) {
      long[] v = new long[n]; int[] want = new int[n];
      for (int i = 0; i < n; i++) {
        v[i] = i % 50 < 20 ? 1 : r.nextInt(1 << depth);
        want[i] = OPAQUE | (depth < 24 ? palette[(int)v[i]] : (int)(v[i] & 255) << 16 | (int)v[i] & 0xFF00 | (int)(v[i] >> 16));
      }
      t(depth + (packed ? " packed" : " plain"), file(w, h, depth, depth, v, depth < 24 ? Arrays.copyOf(palette, 1 << depth) : null, 0, packed, 0, 0), w, h, want);
    }
    long[] v = new long[n]; int[] half = new int[n], clear = new int[n], mask = new int[n], grey = new int[n];
    for (int i = 0; i < n; i++) {
      int c = r.nextInt(64); boolean on = r.nextBoolean(); v[i] = c | (on ? 64 : 0);
      half[i] = OPAQUE | (c < 32 ? palette[c] : palette[c - 32] >> 1 & 0x7F7F7F);
      clear[i] = c == 3 ? 0 : OPAQUE | palette[c];
      mask[i] = on ? OPAQUE | palette[c] : 0;
      grey[i] = OPAQUE | c * 4 * 0x10101;
    }
    t("halfbrite", file(w, h, 6, 6, v, Arrays.copyOf(palette, 32), 0x80, true, 0, 0), w, h, half);
    t("transparent", file(w, h, 6, 6, v, Arrays.copyOf(palette, 64), 0, true, 2, 3), w, h, clear);
    t("mask", file(w, h, 6, 7, v, Arrays.copyOf(palette, 64), 0, true, 1, 0), w, h, mask);
    t("no palette", file(w, h, 6, 6, v, null, 0, true, 0, 0), w, h, grey);
    for (int depth : new int[] { 6, 8 }) {
      int[] want = new int[n]; int bits = depth - 2;
      for (int i = 0, red = 0, green = 0, blue = 0; i < n; i++) {
        if (i % w == 0) { red = palette[0] >> 16; green = palette[0] >> 8 & 255; blue = palette[0] & 255; }
        int c = r.nextInt(1 << depth), low = c % (1 << bits), full = depth == 6 ? low * 17 : low * 4 + low / 16; v[i] = c;
        switch (c >> bits) { case 0 -> { red = palette[low] >> 16; green = palette[low] >> 8 & 255; blue = palette[low] & 255; } case 1 -> blue = full; case 2 -> red = full; case 3 -> green = full; }
        want[i] = OPAQUE | red << 16 | green << 8 | blue;
      }
      t("HAM" + depth, file(w, h, depth, depth, v, Arrays.copyOf(palette, 1 << bits), 0x800, true, 0, 0), w, h, want);
    }
    byte[] whole = file(w, h, 5, 5, v, Arrays.copyOf(palette, 32), 0, true, 0, 0);
    // Damaged files: an exception or a picture, but an end
    int ends = 0;
    for (int i = 0; i < 60; i++) { byte[] b = Arrays.copyOf(whole, i < 30 ? whole.length * i / 30 : whole.length); if (i >= 30) b[20 + r.nextInt(100)] = (byte)r.nextInt(256); try { io(b, new int[2]); } catch (IOException | IllegalArgumentException | NegativeArraySizeException | OutOfMemoryError e) { } ends++; }
    System.out.println("damaged " + ends);
  }
}
