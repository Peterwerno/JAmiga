/*
 * File:    ci/java17/ColourTest.java
 * Project: JAmiga
 *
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
 *
 */

import java.awt.*;
import java.awt.color.*;
import java.awt.image.*;
import java.util.Arrays;
import java.util.zip.CRC32;

/** Colour profiles: colour spaces, tags and ColorConvertOp. */
public class ColourTest {
    private static final int[] SPACES = {
        ColorSpace.CS_sRGB, ColorSpace.CS_LINEAR_RGB, ColorSpace.CS_CIEXYZ, ColorSpace.CS_PYCC, ColorSpace.CS_GRAY
    };
    private static final String[] NAMES = {"sRGB", "linear", "XYZ", "PYCC", "Gray"};

    private static String sum(byte[] b) {
        if (b == null) return "null";
        var c = new CRC32();
        // (the JDK writes the system of its own into the header)
        for (int i = 0; i < b.length; i++) c.update(b.length == 128 && i / 4 == 10 ? 0 : b[i]);
        return b.length + " bytes " + Long.toHexString(c.getValue());
    }

    private static String text(float[] f) {
        var s = new StringBuilder();
        for (float v : f) s.append(' ').append(Math.round(v * 1000) / 1000f);
        return s.toString();
    }

    private static BufferedImage picture(int type) {
        var p = new BufferedImage(40, 30, type);
        boolean alpha = p.getColorModel().hasAlpha();
        for (int y = 0; y < 30; y++)
            for (int x = 0; x < 40; x++) p.setRGB(x, y, (alpha ? (x * 6 + y) << 24 : 0xff000000) | (x * 6) << 16 | (y * 8) << 8 | (255 - x * 3 - y * 4));
        return p;
    }

    private static void convert(int from, int to) {
        var source = picture(from);
        var target = new BufferedImage(40, 30, to);
        new ColorConvertOp(null).filter(source, target);
        var s = new StringBuilder("Convert " + from + " " + to);
        for (int i = 0; i < 5; i++) s.append(' ').append(Integer.toHexString(target.getRGB(7 * i + 3, 6 * i + 2)));
        System.out.println(s);
    }

    private static void refused(String name, Runnable r) {
        try {
            r.run();
            System.out.println(name + ": works");
        } catch (RuntimeException e) {
            System.out.println(name + ": " + e);
        }
    }

    public static void main(String[] args) throws Exception {
        for (int i = 0; i < SPACES.length; i++) {
            var p = ICC_Profile.getInstance(SPACES[i]);
            System.out.println(NAMES[i] + " " + p.getClass().getSimpleName() + " " + p.getMajorVersion() + "." + p.getMinorVersion() + " class "
                + p.getProfileClass() + " type " + p.getColorSpaceType() + " " + p.getPCSType() + " " + p.getNumComponents());
            for (int tag : new int[] {ICC_Profile.icSigHead, ICC_Profile.icSigMediaWhitePointTag, ICC_Profile.icSigRedTRCTag, ICC_Profile.icSigGrayTRCTag,
                ICC_Profile.icSigCopyrightTag}) System.out.println("  " + sum(p.getData(tag)));
            var c = ColorSpace.getInstance(SPACES[i]);
            for (var rgb : new float[][] {{0, 0, 0}, {1, 1, 1}, {0.5f, 0.5f, 0.5f}, {1, 0.2f, 0.1f}, {0.1f, 0.4f, 0.9f}}) {
                float[] there = c.fromRGB(rgb), xyz = c.toCIEXYZ(there);
                System.out.println(" " + text(rgb) + " ->" + text(there) + " ->" + text(c.toRGB(there)) + ", XYZ" + text(xyz) + " ->" + text(c.fromCIEXYZ(xyz)));
            }
        }
        int[] types = {BufferedImage.TYPE_INT_RGB, BufferedImage.TYPE_INT_ARGB, BufferedImage.TYPE_INT_BGR, BufferedImage.TYPE_3BYTE_BGR,
            BufferedImage.TYPE_4BYTE_ABGR, BufferedImage.TYPE_BYTE_GRAY, BufferedImage.TYPE_USHORT_GRAY, BufferedImage.TYPE_USHORT_565_RGB};
        for (int from : types) for (int to : types) convert(from, to);

        var colours = new ColorConvertOp(ColorSpace.getInstance(ColorSpace.CS_LINEAR_RGB), null).filter(picture(BufferedImage.TYPE_INT_RGB), null);
        System.out.println("Linear: " + Arrays.toString(colours.getRaster().getPixel(20, 10, (int[]) null)));
        var space = new Color(200, 100, 50).getColorComponents(ColorSpace.getInstance(ColorSpace.CS_CIEXYZ), null);
        System.out.println("Color:" + text(space));

        // A profile can be written, read and changed
        byte[] data = ICC_Profile.getInstance(ColorSpace.CS_sRGB).getData();
        System.out.println("Data: " + (data.length > 3000));
        var mine = ICC_Profile.getInstance(data);
        byte[] text = "text\0\0\0\0JAmiga\0".getBytes("ISO-8859-1");
        mine.setData(ICC_Profile.icSigCopyrightTag, text);
        System.out.println("Changed: " + new String(mine.getData(ICC_Profile.icSigCopyrightTag), "ISO-8859-1").substring(8, 14));
        byte[] head = mine.getData(ICC_Profile.icSigHead);
        head[ICC_Profile.icHdrRenderingIntent + 3] = 2;
        mine.setData(ICC_Profile.icSigHead, head);
        var again = ICC_Profile.getInstance(mine.getData());
        System.out.println("Again: " + again.getData(ICC_Profile.icSigHead)[ICC_Profile.icHdrRenderingIntent + 3] + " "
            + sum(again.getData(ICC_Profile.icSigCopyrightTag)) + " " + sum(again.getData(ICC_Profile.icSigRedTRCTag)));
        System.out.println("Red:" + text(new ICC_ColorSpace(again).toCIEXYZ(new float[] {1, 0, 0})));
        refused("Not a profile", () -> ICC_Profile.getInstance(new byte[200]));
        refused("Too short", () -> ICC_Profile.getInstance(new byte[20]));
        refused("Not a tag", () -> mine.setData(ICC_Profile.icSigCopyrightTag, new byte[2]));
        refused("Not a header", () -> mine.setData(ICC_Profile.icSigHead, new byte[5]));
    }
}
