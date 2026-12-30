/*
 * Bildwandler.java - converts pictures and tells what is in them. It shows
 * javax.imageio with readers, writers, their parameters and the metadata.
 *
 * Java 1.4 source level.
 *
 *   java Bildwandler <picture>                    describes it
 *   java Bildwandler <picture> <new file> [<quality>] [klein <n>]
 *
 * The name of the new file says what it becomes: .png, .jpg or .bmp. The
 * quality (1 to 100) is for JPEG; "klein 4" takes only every fourth pixel.
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

import java.awt.image.BufferedImage;
import java.io.File;
import java.io.IOException;
import java.util.Iterator;
import javax.imageio.IIOImage;
import javax.imageio.ImageIO;
import javax.imageio.ImageReadParam;
import javax.imageio.ImageReader;
import javax.imageio.ImageWriteParam;
import javax.imageio.ImageWriter;
import javax.imageio.metadata.IIOMetadata;
import javax.imageio.metadata.IIOMetadataFormatImpl;
import javax.imageio.stream.ImageInputStream;
import javax.imageio.stream.ImageOutputStream;
import org.w3c.dom.Element;
import org.w3c.dom.NodeList;

public class Bildwandler {
    /** The texts in the language of the user, examples/texte */
    static final Texte T = new Texte("Bildwandler");
    private static ImageReader open(File file) throws IOException {
        if(!file.exists()) throw new IOException(T.get("missing", file));
        ImageInputStream in = ImageIO.createImageInputStream(file);
        Iterator readers = ImageIO.getImageReaders(in);
        if(!readers.hasNext()) throw new IOException(T.get("unknown", file));
        ImageReader reader = (ImageReader)readers.next();
        reader.setInput(in);
        return reader;
    }

    private static void describe(File file) throws IOException {
        ImageReader reader = open(file);
        int count = reader.getNumImages(true);
        System.out.println(file + ": " + reader.getFormatName().toUpperCase() + ", " + file.length() + " Bytes" +
                           (count > 1 ? T.get("images", "" + count) : ""));
        for(int i = 0; i < count; i++) {
            System.out.println("  " + reader.getWidth(i) + " x " + reader.getHeight(i));
            IIOMetadata data = reader.getImageMetadata(i);
            if(data == null || !data.isStandardMetadataFormatSupported()) continue;
            Element tree = (Element)data.getAsTree(IIOMetadataFormatImpl.standardMetadataFormatName);
            NodeList texts = tree.getElementsByTagName("TextEntry");
            for(int k = 0; k < texts.getLength(); k++) {
                Element text = (Element)texts.item(k);
                System.out.println("  " + (text.getAttribute("keyword") + " ").trim() + ": " + text.getAttribute("value"));
            }
        }
        reader.dispose();
    }

    /** JPEG and BMP know no transparency: there the picture is put on white */
    private static BufferedImage opaque(BufferedImage image) {
        if(!image.getColorModel().hasAlpha()) return image;
        int w = image.getWidth(), h = image.getHeight();
        BufferedImage result = new BufferedImage(w, h, BufferedImage.TYPE_INT_RGB);
        int[] row = new int[w];
        for(int y = 0; y < h; y++) {
            image.getRGB(0, y, w, 1, row, 0, w);
            for(int x = 0; x < w; x++) {
                int p = row[x], a = p >>> 24;
                if(a == 255) continue;
                int white = (255 - a) * 255;
                row[x] = ((p >> 16 & 255) * a + white) / 255 << 16 | ((p >> 8 & 255) * a + white) / 255 << 8 | ((p & 255) * a + white) / 255;
            }
            result.setRGB(0, y, w, 1, row, 0, w);
        }
        return result;
    }

    private static void convert(File from, File to, int step, int quality) throws IOException {
        ImageReader reader = open(from);
        ImageReadParam part = reader.getDefaultReadParam();
        part.setSourceSubsampling(step, step, 0, 0);
        BufferedImage image = reader.read(0, part);

        String name = to.getName(), format = name.substring(name.lastIndexOf('.') + 1).toLowerCase();
        Iterator writers = ImageIO.getImageWritersBySuffix(format);
        if(!writers.hasNext()) throw new IOException(T.get("formats"));
        if(!format.equals("png")) image = opaque(image);
        ImageWriter writer = (ImageWriter)writers.next();
        ImageWriteParam how = writer.getDefaultWriteParam();
        if(quality > 0 && how.canWriteCompressed()) {
            how.setCompressionMode(ImageWriteParam.MODE_EXPLICIT);
            how.setCompressionType(how.getCompressionTypes()[0]);
            how.setCompressionQuality(quality / 100f);
        }
        to.delete();
        ImageOutputStream out = ImageIO.createImageOutputStream(to);
        writer.setOutput(out);
        writer.write(null, new IIOImage(image, null, reader.getImageMetadata(0)), how);
        out.close();
        reader.dispose();
        System.out.println(to + ": " + image.getWidth() + " x " + image.getHeight() + ", " + to.length() + " Bytes");
    }

    public static void main(String[] args) {
        try {
            if(args.length == 0) System.out.println(T.get("usage"));
            else if(args.length == 1) describe(new File(args[0]));
            else {
                int step = 1, quality = 0;
                for(int i = 2; i < args.length; i++) {
                    if((args[i].equals("klein") || args[i].equals("small")) && i + 1 < args.length) step = Integer.parseInt(args[++i]);
                    else quality = Integer.parseInt(args[i]);
                }
                if(step < 1 || quality < 0 || quality > 100) throw new NumberFormatException(T.get("impossible"));
                convert(new File(args[0]), new File(args[1]), step, quality);
            }
        }
        catch(NumberFormatException e) {
            System.out.println(T.get("badNumber", e.getMessage()));
        }
        catch(IOException e) {
            System.out.println(e.getMessage());
        }
    }
}
