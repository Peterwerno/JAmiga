/*
 * StandardFormat.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package javax.imageio.metadata;

import java.util.ArrayList;
import java.util.StringTokenizer;
import javax.imageio.ImageTypeSpecifier;

/** The format "javax_imageio_1.0", which is the same for pictures of all kinds */
class StandardFormat extends IIOMetadataFormatImpl {
    StandardFormat() {
        super(standardMetadataFormatName, CHILD_POLICY_SOME);
        addElement("Chroma", standardMetadataFormatName, CHILD_POLICY_SOME);
        choice("Chroma", "ColorSpaceType", "name", "XYZ Lab Luv YCbCr Yxy YCCK PhotoYCC RGB GRAY HSV HLS CMYK CMY " +
               "2CLR 3CLR 4CLR 5CLR 6CLR 7CLR 8CLR 9CLR ACLR BCLR CCLR DCLR ECLR FCLR");
        list("Chroma", "NumChannels", 0);
        value("Chroma", "Gamma", DATATYPE_FLOAT);
        flag("Chroma", "BlackIsZero");
        addElement("Palette", "Chroma", 0, Integer.MAX_VALUE);
        colour("Palette", "PaletteEntry", true);
        addAttribute("PaletteEntry", "alpha", DATATYPE_INTEGER, false, "255");
        value("Chroma", "BackgroundIndex", DATATYPE_INTEGER);
        colour("Chroma", "BackgroundColor", false);

        addElement("Compression", standardMetadataFormatName, CHILD_POLICY_SOME);
        value("Compression", "CompressionTypeName", DATATYPE_STRING);
        flag("Compression", "Lossless");
        value("Compression", "NumProgressiveScans", DATATYPE_INTEGER);
        value("Compression", "BitRate", DATATYPE_FLOAT);

        addElement("Data", standardMetadataFormatName, CHILD_POLICY_SOME);
        choice("Data", "PlanarConfiguration", "value", "PixelInterleaved PlaneInterleaved LineInterleaved TileInterleaved");
        choice("Data", "SampleFormat", "value", "SignedIntegral UnsignedIntegral Real Index");
        list("Data", "BitsPerSample", 1);
        list("Data", "SignificantBitsPerSample", 1);
        list("Data", "SampleMSB", 1);

        addElement("Dimension", standardMetadataFormatName, CHILD_POLICY_SOME);
        value("Dimension", "PixelAspectRatio", DATATYPE_FLOAT);
        choice("Dimension", "ImageOrientation", "value", "Normal Rotate90 Rotate180 Rotate270 FlipH FlipV FlipHRotate90 FlipVRotate90");
        String[] ways = { "PixelSize", "PhysicalPixelSpacing", "Position", "PixelOffset", "ScreenSize" };
        for(int i = 0; i < ways.length; i++) {
            value("Dimension", "Horizontal" + ways[i], i < 3 ? DATATYPE_FLOAT : DATATYPE_INTEGER);
            value("Dimension", "Vertical" + ways[i], i < 3 ? DATATYPE_FLOAT : DATATYPE_INTEGER);
        }

        addElement("Document", standardMetadataFormatName, CHILD_POLICY_SOME);
        value("Document", "FormatVersion", DATATYPE_STRING);
        choice("Document", "SubimageInterpretation", "value", "Standalone SinglePage FullResolution ReducedResolution PyramidLayer " +
               "Preview VolumeSlice ObjectView Panorama AnimationFrame TransparencyMask CompositingLayer SpectralSlice Unknown");
        time("ImageCreationTime");
        time("ImageModificationTime");

        addElement("Text", standardMetadataFormatName, 0, Integer.MAX_VALUE);
        addElement("TextEntry", "Text", CHILD_POLICY_EMPTY);
        addAttribute("TextEntry", "keyword", DATATYPE_STRING, false, null);
        addAttribute("TextEntry", "value", DATATYPE_STRING, true, null);
        addAttribute("TextEntry", "language", DATATYPE_STRING, false, null);
        addAttribute("TextEntry", "encoding", DATATYPE_STRING, false, null);
        addAttribute("TextEntry", "compression", DATATYPE_STRING, false, "none", words("none lzw zip bzip other"));

        addElement("Transparency", standardMetadataFormatName, CHILD_POLICY_SOME);
        addElement("Alpha", "Transparency", CHILD_POLICY_EMPTY);
        addAttribute("Alpha", "value", DATATYPE_STRING, false, "none", words("none premultiplied nonpremultiplied"));
        value("Transparency", "TransparentIndex", DATATYPE_INTEGER);
        list("Transparency", "TransparentColor", 0);
        tiles("TileTransparencies", "TransparentTile");
        tiles("TileOpacities", "OpaqueTile");
    }

    private static ArrayList words(String s) {
        ArrayList list = new ArrayList();
        for(StringTokenizer t = new StringTokenizer(s); t.hasMoreTokens();) list.add(t.nextToken());
        return list;
    }

    private void value(String parent, String name, int type) {
        addElement(name, parent, CHILD_POLICY_EMPTY);
        addAttribute(name, "value", type, true, null);
    }

    private void choice(String parent, String name, String attribute, String values) {
        addElement(name, parent, CHILD_POLICY_EMPTY);
        addAttribute(name, attribute, DATATYPE_STRING, true, null, words(values));
    }

    private void flag(String parent, String name) {
        addElement(name, parent, CHILD_POLICY_EMPTY);
        addBooleanAttribute(name, "value", true, true);
    }

    private void list(String parent, String name, int min) {
        addElement(name, parent, CHILD_POLICY_EMPTY);
        addAttribute(name, "value", DATATYPE_INTEGER, true, min, Integer.MAX_VALUE);
    }

    private void colour(String parent, String name, boolean index) {
        addElement(name, parent, CHILD_POLICY_EMPTY);
        if(index) addAttribute(name, "index", DATATYPE_INTEGER, true, null);
        addAttribute(name, "red", DATATYPE_INTEGER, true, null);
        addAttribute(name, "green", DATATYPE_INTEGER, true, null);
        addAttribute(name, "blue", DATATYPE_INTEGER, true, null);
    }

    private void time(String name) {
        value("Document", name, DATATYPE_INTEGER);
        removeAttribute(name, "value");
        addAttribute(name, "year", DATATYPE_INTEGER, true, null);
        addAttribute(name, "month", DATATYPE_INTEGER, true, null, "1", "12", true, true);
        addAttribute(name, "day", DATATYPE_INTEGER, true, null, "1", "31", true, true);
        addAttribute(name, "hour", DATATYPE_INTEGER, false, "0", "0", "23", true, true);
        addAttribute(name, "minute", DATATYPE_INTEGER, false, "0", "0", "59", true, true);
        addAttribute(name, "second", DATATYPE_INTEGER, false, "0", "0", "60", true, true);
    }

    private void tiles(String name, String tile) {
        addElement(name, "Transparency", 0, Integer.MAX_VALUE);
        addElement(tile, name, CHILD_POLICY_EMPTY);
        addAttribute(tile, "x", DATATYPE_INTEGER, true, null);
        addAttribute(tile, "y", DATATYPE_INTEGER, true, null);
    }

    public boolean canNodeAppear(String elementName, ImageTypeSpecifier type) {
        return true;
    }
}
