import java.awt.*;
import java.awt.geom.*;
import java.awt.image.*;
import java.io.*;
import java.util.function.Consumer;
import java.util.zip.CRC32;
import javax.imageio.*;

/** Drawing into pictures and files with pictures, without a window. */
public class DrawTest {
    private static final int W = 160, H = 120;

    private static String sum(BufferedImage i) {
        var c = new CRC32();
        for (int p : i.getRGB(0, 0, i.getWidth(), i.getHeight(), null, 0, i.getWidth())) {
            c.update(p >> 24);
            c.update(p >> 16);
            c.update(p >> 8);
            c.update(p);
        }
        return Long.toHexString(c.getValue());
    }

    private static void draw(String name, Consumer<Graphics2D> how) {
        var line = new StringBuilder(name);
        for (int type : new int[] {BufferedImage.TYPE_INT_RGB, BufferedImage.TYPE_INT_ARGB, BufferedImage.TYPE_3BYTE_BGR, BufferedImage.TYPE_USHORT_565_RGB}) {
            var i = new BufferedImage(W, H, type);
            var g = i.createGraphics();
            g.setColor(Color.WHITE);
            g.fillRect(0, 0, W, H);
            g.setColor(new Color(0x3060C0));
            how.accept(g);
            g.dispose();
            line.append(' ').append(sum(i));
        }
        System.out.println(line);
    }

    private static BufferedImage picture(int type) {
        var i = new BufferedImage(W, H, type);
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) i.setRGB(x, y, 0xFF000000 | x * 255 / W << 16 | y * 255 / H << 8 | (x * y & 0xFF));
        return i;
    }

    public static void main(String[] args) throws Exception {
        System.setProperty("java.awt.headless", "true");
        ImageIO.setUseCache(false);
        draw("fillRect", g -> g.fillRect(10, 20, 80, 50));
        draw("drawRect", g -> g.drawRect(10, 20, 80, 50));
        draw("drawLine", g -> {
            for (int i = 0; i < 20; i++) g.drawLine(80, 60, i * 9 - 5, i * 7 - 10);
        });
        draw("fillPolygon", g -> g.fillPolygon(new int[] {10, 150, 40, 80, 120}, new int[] {40, 50, 110, 5, 100}, 5));
        draw("fillOval", g -> g.fillOval(15, 12, 101, 77));
        draw("drawOval", g -> g.drawOval(15, 12, 101, 77));
        draw("clip", g -> {
            g.clipRect(30, 30, 50, 40);
            g.fillOval(15, 12, 101, 77);
        });
        draw("copyArea", g -> {
            g.fillOval(5, 5, 40, 30);
            g.copyArea(0, 0, 60, 50, 70, 40);
        });
        draw("xor", g -> {
            g.setColor(new Color(0x3060FF));
            g.fillRect(10, 10, 60, 60);
            g.setXORMode(Color.YELLOW);
            g.fillRect(40, 40, 60, 60);
        });
        draw("picture", g -> g.drawImage(picture(BufferedImage.TYPE_INT_RGB), 12, 7, null));
        draw("scaled", g -> g.drawImage(picture(BufferedImage.TYPE_INT_RGB), 5, 5, 95, 61, null));
        draw("stroke", g -> {
            g.setStroke(new BasicStroke(5, BasicStroke.CAP_BUTT, BasicStroke.JOIN_MITER, 10, new float[] {12, 9}, 0));
            g.draw(new Rectangle(20, 20, 100, 70));
        });
        draw("smooth", g -> {
            g.setRenderingHint(RenderingHints.KEY_ANTIALIASING, RenderingHints.VALUE_ANTIALIAS_ON);
            g.setColor(Color.BLACK);
            g.fill(new RoundRectangle2D.Double(20, 20, 100, 70, 30, 30));
        });

        for (String format : new String[] {"png", "gif", "bmp", "jpg"}) {
            var out = new ByteArrayOutputStream();
            boolean written = ImageIO.write(picture(format.equals("gif") ? BufferedImage.TYPE_BYTE_GRAY : BufferedImage.TYPE_INT_RGB), format, out);
            var back = ImageIO.read(new ByteArrayInputStream(out.toByteArray()));
            System.out.println(format + " " + written + " " + (format.equals("png") ? "" : out.size() + " ") + back.getWidth() + "x" + back.getHeight() + " " + sum(back));
            var image = Toolkit.getDefaultToolkit().createImage(out.toByteArray());
            var tracker = new MediaTracker(new Component() { });
            tracker.addImage(image, 0);
            if (format.equals("bmp")) continue;
            tracker.waitForAll();
            var copy = new BufferedImage(W, H, BufferedImage.TYPE_INT_ARGB);
            copy.createGraphics().drawImage(image, 0, 0, null);
            System.out.println(format + " " + tracker.isErrorAny() + " " + sum(copy));
        }
        var cross = new Area(new Rectangle(10, 40, 100, 20));
        cross.add(new Area(new Rectangle(50, 0, 20, 100)));
        System.out.println(cross.getBounds() + " " + cross.contains(60, 90) + " " + cross.contains(20, 20));
    }
}
