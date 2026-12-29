/*
 * Meta.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.imageio;

import javax.imageio.metadata.*;
import org.w3c.dom.Node;

/**
 * What a file says about its picture. It is kept as the tree of the
 * file's own format; the standard tree is made from that when a program
 * asks for it.
 */
final class Meta extends IIOMetadata {
    static final String PNG = "javax_imageio_png_1.0", JPEG = "javax_imageio_jpeg_image_1.0",
        GIF = "javax_imageio_gif_image_1.0", GIF_STREAM = "javax_imageio_gif_stream_1.0", BMP = "javax_imageio_bmp_1.0";

    /** The order in a PNG tree */
    private static final String CHUNKS = "IHDR PLTE bKGD cHRM gAMA hIST iCCP iTXt pHYs sBIT sPLT sRGB tEXt tIME tRNS zTXt UnknownChunks ";
    /** Nodes to which others are added, the rest is replaced */
    private static final String LISTS = " iTXt tEXt zTXt UnknownChunks sPLT ApplicationExtensions CommentExtensions ";

    IIOMetadataNode root;
    private IIOMetadataNode first;
    private final boolean readOnly;

    Meta(String format, boolean readOnly) {
        super(true, format, null, null, null);
        this.readOnly = readOnly;
        root = new IIOMetadataNode(format);
    }

    /** For reset(): the state that the reader or writer has made */
    Meta done() {
        if(!readOnly) first = (IIOMetadataNode)root.cloneNode(true);
        return this;
    }

    /* ----- trees ----- */

    /**
     * Adds an element
     *
     * @param attributes (String) as "name=value|name=value", null: none
     */
    static IIOMetadataNode add(IIOMetadataNode parent, String name, String attributes) {
        IIOMetadataNode n = new IIOMetadataNode(name);
        for(int i = 0; attributes != null && i < attributes.length();) {
            int equal = attributes.indexOf('=', i), end = attributes.indexOf('|', i);
            if(end < 0) end = attributes.length();
            n.setAttribute(attributes.substring(i, equal), attributes.substring(equal + 1, end));
            i = end + 1;
        }
        if(parent != null) parent.appendChild(n);
        return n;
    }

    static IIOMetadataNode value(IIOMetadataNode parent, String name, String value) {
        IIOMetadataNode n = add(parent, name, null);
        n.setAttribute("value", value);
        return n;
    }

    static String truth(boolean b) {
        return b ? "TRUE" : "FALSE";
    }

    static IIOMetadataNode find(Node n, String name) {
        for(n = n == null ? null : n.getFirstChild(); n != null; n = n.getNextSibling())
            if(name.equals(n.getNodeName())) return (IIOMetadataNode)n;
        return null;
    }

    /** "" when it is not there */
    static String attribute(Node n, String name) {
        Node a = n == null || n.getAttributes() == null ? null : n.getAttributes().getNamedItem(name);
        return a == null ? "" : a.getNodeValue();
    }

    static int number(Node n, String name, int otherwise) {
        try {
            return Integer.parseInt(attribute(n, name));
        }
        catch(NumberFormatException e) {
            return otherwise;
        }
    }

    /** The element in the main tree, made when it is not there yet */
    IIOMetadataNode element(String name) {
        IIOMetadataNode n = find(root, name);
        if(n != null) return n;
        n = new IIOMetadataNode(name);
        Node before = null;
        if(nativeMetadataFormatName == PNG) {
            int place = CHUNKS.indexOf(name + " ");
            for(before = root.getFirstChild(); before != null; before = before.getNextSibling())
                if(CHUNKS.indexOf(before.getNodeName() + " ") > place) break;
        }
        root.insertBefore(n, before);
        return n;
    }

    /* ----- IIOMetadata ----- */

    public boolean isReadOnly() {
        return readOnly;
    }

    public IIOMetadataFormat getMetadataFormat(String name) {
        // The descriptions of the formats are not there
        return nativeMetadataFormatName.equals(name) ? null : super.getMetadataFormat(name);
    }

    public Node getAsTree(String name) {
        if(nativeMetadataFormatName.equals(name)) return root.cloneNode(true);
        if(IIOMetadataFormatImpl.standardMetadataFormatName.equals(name)) return getStandardTree();
        throw new IllegalArgumentException("Not a recognized format!");
    }

    private void check() {
        if(readOnly) throw new IllegalStateException("Metadata is read-only!");
    }

    public void reset() {
        check();
        if(nativeMetadataFormatName == JPEG && first != null) root = (IIOMetadataNode)first.cloneNode(true);
        else root = new IIOMetadataNode(nativeMetadataFormatName);
    }

    public void setFromTree(String name, Node tree) throws IIOInvalidTreeException {
        check();
        IIOMetadataNode old = root;
        if(nativeMetadataFormatName.equals(name)) root = new IIOMetadataNode(nativeMetadataFormatName);
        else reset();
        try {
            mergeTree(name, tree);
        }
        catch(IIOInvalidTreeException e) {
            root = old;
            throw e;
        }
    }

    public void mergeTree(String name, Node tree) throws IIOInvalidTreeException {
        check();
        boolean own = nativeMetadataFormatName.equals(name);
        if(!own && !IIOMetadataFormatImpl.standardMetadataFormatName.equals(name)) throw new IllegalArgumentException("Not a recognized format!");
        if(tree == null) throw new IllegalArgumentException("root == null!");
        if(!name.equals(tree.getNodeName())) throw new IIOInvalidTreeException("Root must be " + name, tree);
        if(!own) mergeStandard(tree);
        else for(Node n = tree.getFirstChild(); n != null; n = n.getNextSibling()) {
            String s = n.getNodeName();
            if(nativeMetadataFormatName == PNG && CHUNKS.indexOf(s + " ") < 0) throw new IIOInvalidTreeException("Unknown child of root node!", n);
            if(s.equals("markerSequence")) mergeMarkers(n);
            else if(LISTS.indexOf(" " + s + " ") >= 0 && !s.equals("sPLT"))
                for(Node c = n.getFirstChild(); c != null; c = c.getNextSibling()) element(s).appendChild(copy(c));
            else root.replaceChild(copy(n), element(s));
        }
    }

    /** The tree of a program may be made of other nodes */
    private static IIOMetadataNode copy(Node n) {
        if(n instanceof IIOMetadataNode) return (IIOMetadataNode)n.cloneNode(true);
        IIOMetadataNode r = new IIOMetadataNode(n.getNodeName());
        for(int i = 0; n.getAttributes() != null && i < n.getAttributes().getLength(); i++)
            r.setAttribute(n.getAttributes().item(i).getNodeName(), n.getAttributes().item(i).getNodeValue());
        for(Node c = n.getFirstChild(); c != null; c = c.getNextSibling())
            if(c.getNodeType() == Node.ELEMENT_NODE) r.appendChild(copy(c));
        return r;
    }

    /** Comments and unknown markers are added, the others replaced */
    private void mergeMarkers(Node from) {
        IIOMetadataNode to = element("markerSequence");
        boolean empty = !to.hasChildNodes();
        for(Node n = from.getFirstChild(); n != null; n = n.getNextSibling()) {
            String s = n.getNodeName();
            IIOMetadataNode old = empty || s.equals("com") || s.equals("unknown") || s.equals("dqt") || s.equals("dht") ? null : find(to, s);
            if(old != null) to.replaceChild(copy(n), old);
            else to.insertBefore(copy(n), empty ? null : find(to, "sos"));
        }
    }

    private void mergeStandard(Node tree) {
        IIOMetadataNode size = find(tree, "Dimension"), text = find(tree, "Text");
        boolean png = nativeMetadataFormatName == PNG;
        float x = real(find(size, "HorizontalPixelSize")), y = real(find(size, "VerticalPixelSize")),
              ratio = real(find(size, "PixelAspectRatio"));
        if(x <= 0) x = y;
        if(y <= 0) y = x;
        if(png) {
            if(x > 0) physical(Math.round(1000 / x), Math.round(1000 / y), "meter");
            else if(ratio > 0) physical(ratio >= 1 ? Math.round(1000 * ratio) : 1000, ratio >= 1 ? 1000 : Math.round(1000 / ratio), "unknown");
            float gamma = real(find(find(tree, "Chroma"), "Gamma"));
            if(gamma > 0) element("gAMA").setAttribute("value", Integer.toString(Math.round(gamma * 100000)));
            IIOMetadataNode time = find(find(tree, "Document"), "ImageModificationTime");
            if(time != null) {
                IIOMetadataNode t = element("tIME");
                String[] names = { "year", "month", "day", "hour", "minute", "second" };
                for(int i = 0; i < 6; i++) t.setAttribute(names[i], Integer.toString(number(time, names[i], i == 1 || i == 2 ? 1 : 0)));
            }
        }
        else if(nativeMetadataFormatName == JPEG && find(find(root, "JPEGvariety"), "app0JFIF") != null) {
            IIOMetadataNode jfif = find(find(root, "JPEGvariety"), "app0JFIF");
            int unit = -1, dx = 0, dy = 0;
            if(x > 0) {
                unit = 2;               // per cm
                dx = Math.round(10 / x);
                dy = Math.round(10 / y);
            }
            else if(ratio > 0) {
                unit = 0;
                dx = ratio >= 1 ? Math.round(100 * ratio) : 100;
                dy = ratio >= 1 ? 100 : Math.round(100 / ratio);
            }
            if(unit >= 0 && dx > 0 && dy > 0 && dx < 65536 && dy < 65536) {
                jfif.setAttribute("resUnits", Integer.toString(unit));
                jfif.setAttribute("Xdensity", Integer.toString(dx));
                jfif.setAttribute("Ydensity", Integer.toString(dy));
            }
        }
        for(Node n = text == null ? null : text.getFirstChild(); n != null; n = n.getNextSibling()) {
            String key = attribute(n, "keyword"), value = attribute(n, "value"), language = attribute(n, "language");
            if(!png) {
                IIOMetadataNode c = new IIOMetadataNode("com"), markers = element("markerSequence");
                c.setAttribute("comment", value);
                c.setUserObject(PNGWriter.latin(value));
                markers.insertBefore(c, find(markers, "sos"));
                continue;
            }
            if(key.length() == 0) key = "Comment";
            boolean zip = attribute(n, "compression").equals("zip"), latin = true;
            for(int i = 0; i < value.length(); i++) latin &= value.charAt(i) < 256;
            IIOMetadataNode e;
            if(!latin || language.length() > 0) {
                e = add(element("iTXt"), "iTXtEntry", null);
                e.setAttribute("keyword", key);
                e.setAttribute("compressionFlag", truth(zip));
                e.setAttribute("compressionMethod", "0");
                e.setAttribute("languageTag", language);
                e.setAttribute("translatedKeyword", "");
                e.setAttribute("text", value);
            }
            else if(zip) {
                e = add(element("zTXt"), "zTXtEntry", null);
                e.setAttribute("keyword", key);
                e.setAttribute("compressionMethod", "deflate");
                e.setAttribute("text", value);
            }
            else {
                e = add(element("tEXt"), "tEXtEntry", null);
                e.setAttribute("keyword", key);
                e.setAttribute("value", value);
            }
        }
    }

    private void physical(int x, int y, String unit) {
        IIOMetadataNode n = element("pHYs");
        n.setAttribute("pixelsPerUnitXAxis", Integer.toString(x));
        n.setAttribute("pixelsPerUnitYAxis", Integer.toString(y));
        n.setAttribute("unitSpecifier", unit);
    }

    private static float real(Node n) {
        try {
            return Float.parseFloat(attribute(n, "value"));
        }
        catch(NumberFormatException e) {
            return 0;
        }
    }

    /* ----- the standard tree ----- */

    private static IIOMetadataNode named(String name) {
        return new IIOMetadataNode(name);
    }

    /** The channels of a PNG file */
    private int channels() {
        String type = attribute(find(root, "IHDR"), "colorType");
        return type.equals("Grayscale") ? 1 : type.equals("GrayAlpha") ? 2 : type.equals("RGBAlpha") ? 4 :
               type.equals("Palette") && find(root, "tRNS") != null ? 4 : 3;
    }

    private boolean isPalette() {
        return attribute(find(root, "IHDR"), "colorType").equals("Palette");
    }

    /** A palette from the file's own element */
    private static void palette(IIOMetadataNode to, Node from, Node alpha) {
        if(from == null) return;
        to = add(to, "Palette", null);
        for(Node n = from.getFirstChild(); n != null; n = n.getNextSibling()) {
            IIOMetadataNode e = copy(n), r = add(to, "PaletteEntry", null);
            for(int i = 0; i < e.getAttributes().getLength(); i++)
                r.setAttribute(e.getAttributes().item(i).getNodeName(), e.getAttributes().item(i).getNodeValue());
            if(alpha == null) continue;
            String a = "255";
            for(Node k = alpha.getFirstChild(); k != null; k = k.getNextSibling())
                if(attribute(k, "index").equals(r.getAttribute("index"))) a = attribute(k, "alpha");
            r.setAttribute("alpha", a);
        }
    }

    /** The number in an element of a BMP tree */
    private static int object(Node n) {
        Object o = n == null ? null : ((IIOMetadataNode)n).getUserObject();
        return o instanceof Number ? ((Number)o).intValue() : 0;
    }

    protected IIOMetadataNode getStandardChromaNode() {
        IIOMetadataNode n = named("Chroma");
        if(nativeMetadataFormatName == PNG) {
            add(n, "ColorSpaceType", channels() < 3 ? "name=GRAY" : "name=RGB");
            value(n, "NumChannels", Integer.toString(channels()));
            IIOMetadataNode gamma = find(root, "gAMA"), back = find(root, "bKGD"), alpha = find(root, "tRNS");
            if(gamma != null) value(n, "Gamma", Float.toString(number(gamma, "value", 0) * 1e-5F));
            value(n, "BlackIsZero", "TRUE");
            if(isPalette()) palette(n, find(root, "PLTE"), alpha == null ? null : alpha.getFirstChild());
            if(back == null || back.getFirstChild() == null) return n;
            Node c = back.getFirstChild();
            if(attribute(c, "index").length() > 0) value(n, "BackgroundIndex", attribute(c, "index"));
            else {
                String grey = attribute(c, "gray");
                boolean isGrey = grey.length() > 0;
                add(n, "BackgroundColor", "red=" + (isGrey ? grey : attribute(c, "red")) + "|green=" +
                    (isGrey ? grey : attribute(c, "green")) + "|blue=" + (isGrey ? grey : attribute(c, "blue")));
            }
        }
        else if(nativeMetadataFormatName == JPEG) {
            IIOMetadataNode markers = find(root, "markerSequence"), adobe = find(markers, "app14Adobe");
            int count = number(find(markers, "sof"), "numFrameComponents", 0), transform = number(adobe, "transform", -1);
            if(count == 0) return null;
            add(n, "ColorSpaceType", count == 1 ? "name=GRAY" : count == 2 ? "name=GRAY" : count == 3 ? transform == 0 ? "name=RGB" : "name=YCbCr" :
                transform == 2 ? "name=YCCK" : "name=CMYK");
            value(n, "NumChannels", Integer.toString(count));
        }
        else if(nativeMetadataFormatName == BMP) {
            IIOMetadataNode from = find(root, "Palette");
            if(from == null) return null;
            IIOMetadataNode to = add(n, "Palette", null);
            int i = 0;
            for(Node e = from.getFirstChild(); e != null; e = e.getNextSibling(), i++)
                add(to, "PaletteEntry", "index=" + i + "|red=" + (object(find(e, "Red")) & 255) + "|green=" +
                    (object(find(e, "Green")) & 255) + "|blue=" + (object(find(e, "Blue")) & 255));
        }
        else {
            boolean image = nativeMetadataFormatName == GIF;
            add(n, "ColorSpaceType", "name=RGB");
            if(image) value(n, "NumChannels", attribute(find(root, "GraphicControlExtension"), "transparentColorFlag").equals("TRUE") ? "4" : "3");
            value(n, "BlackIsZero", "TRUE");
            IIOMetadataNode table = find(root, image ? "LocalColorTable" : "GlobalColorTable");
            palette(n, table, null);
            if(!image && table != null) value(n, "BackgroundIndex", attribute(table, "backgroundColorIndex"));
        }
        return n;
    }

    protected IIOMetadataNode getStandardCompressionNode() {
        IIOMetadataNode n = named("Compression");
        if(nativeMetadataFormatName == BMP) {
            String[] names = { "BI_RGB", "BI_RLE8", "BI_RLE4", "BI_BITFIELDS" };
            value(n, "CompressionTypeName", names[object(find(root, "Compression")) & 3]);
            return n;
        }
        boolean jpeg = nativeMetadataFormatName == JPEG, png = nativeMetadataFormatName == PNG;
        value(n, "CompressionTypeName", jpeg ? "JPEG" : png ? "deflate" : "lzw");
        value(n, "Lossless", truth(!jpeg));
        int scans = 1;
        if(jpeg) {
            scans = 0;
            Node markers = find(root, "markerSequence");
            for(Node m = markers == null ? null : markers.getFirstChild(); m != null; m = m.getNextSibling())
                if(m.getNodeName().equals("sos")) scans++;
        }
        else if(png) scans = attribute(find(root, "IHDR"), "interlaceMethod").equals("adam7") ? 7 : 1;
        else if(attribute(find(root, "ImageDescriptor"), "interlaceFlag").equals("TRUE")) scans = 4;
        if(nativeMetadataFormatName != GIF_STREAM) value(n, "NumProgressiveScans", Integer.toString(scans));
        return n;
    }

    private static String repeat(String s, int n) {
        StringBuffer b = new StringBuffer(s);
        while(--n > 0) b.append(' ').append(s);
        return b.toString();
    }

    protected IIOMetadataNode getStandardDataNode() {
        IIOMetadataNode n = named("Data");
        if(nativeMetadataFormatName == PNG) {
            value(n, "PlanarConfiguration", "PixelInterleaved");
            value(n, "SampleFormat", isPalette() ? "Index" : "UnsignedIntegral");
            value(n, "BitsPerSample", repeat(attribute(find(root, "IHDR"), "bitDepth"), channels()));
            IIOMetadataNode bits = find(root, "sBIT");
            if(bits == null || bits.getFirstChild() == null) return n;
            StringBuffer b = new StringBuffer();
            for(int i = 0; i < bits.getFirstChild().getAttributes().getLength(); i++)
                b.append(i > 0 ? " " : "").append(bits.getFirstChild().getAttributes().item(i).getNodeValue());
            value(n, "SignificantBitsPerSample", b.toString());
        }
        else if(nativeMetadataFormatName == BMP) {
            int bits = object(find(root, "BitsPerPixel"));
            value(n, "BitsPerSample", bits <= 8 ? repeat("8", 3) : bits > 16 ? "8 8 8" :
                object(find(root, "Compression")) == 3 ? "5 6 5" : "5 5 5");
        }
        else if(nativeMetadataFormatName == JPEG) return null;
        else {
            value(n, "SampleFormat", "Index");
            if(nativeMetadataFormatName == GIF_STREAM)
                value(n, "BitsPerSample", attribute(find(root, "LogicalScreenDescriptor"), "colorResolution"));
        }
        return n;
    }

    protected IIOMetadataNode getStandardDimensionNode() {
        IIOMetadataNode n = named("Dimension");
        if(nativeMetadataFormatName == PNG) {
            IIOMetadataNode p = find(root, "pHYs");
            int x = number(p, "pixelsPerUnitXAxis", 0), y = number(p, "pixelsPerUnitYAxis", 0);
            value(n, "PixelAspectRatio", Float.toString(x == 0 || y == 0 ? 1 : (float)x / y));
            value(n, "ImageOrientation", "Normal");
            if(x > 0 && y > 0 && attribute(p, "unitSpecifier").equals("meter")) {
                value(n, "HorizontalPixelSize", Float.toString(1000F / x));
                value(n, "VerticalPixelSize", Float.toString(1000F / y));
            }
        }
        else if(nativeMetadataFormatName == JPEG) {
            IIOMetadataNode j = find(find(root, "JPEGvariety"), "app0JFIF");
            int x = number(j, "Xdensity", 0), y = number(j, "Ydensity", 0), unit = number(j, "resUnits", 0);
            value(n, "PixelAspectRatio", Float.toString(x == 0 || y == 0 ? 1 : (float)x / y));
            value(n, "ImageOrientation", "normal");
            if(x > 0 && y > 0 && unit > 0) {
                float size = unit == 1 ? 25.4F : 10F;
                value(n, "HorizontalPixelSize", Float.toString(size / x));
                value(n, "VerticalPixelSize", Float.toString(size / y));
            }
        }
        else if(nativeMetadataFormatName == BMP) {
            IIOMetadataNode p = find(root, "PixelsPerMeter");
            int x = object(find(p, "X")), y = object(find(p, "Y"));
            value(n, "PixelAspectRatio", Float.toString(x <= 0 || y <= 0 ? 1 : (float)x / y));
            if(x > 0 && y > 0) {
                value(n, "HorizontalPixelSize", Float.toString(1000F / x));
                value(n, "VerticalPixelSize", Float.toString(1000F / y));
            }
        }
        else if(nativeMetadataFormatName == GIF) {
            IIOMetadataNode d = find(root, "ImageDescriptor");
            value(n, "ImageOrientation", "Normal");
            value(n, "HorizontalPixelOffset", attribute(d, "imageLeftPosition"));
            value(n, "VerticalPixelOffset", attribute(d, "imageTopPosition"));
        }
        else {
            IIOMetadataNode d = find(root, "LogicalScreenDescriptor");
            int ratio = number(d, "pixelAspectRatio", 0);
            value(n, "PixelAspectRatio", Float.toString(ratio == 0 ? 1 : (ratio + 15) / 64F));
            value(n, "ImageOrientation", "Normal");
            value(n, "HorizontalScreenSize", attribute(d, "logicalScreenWidth"));
            value(n, "VerticalScreenSize", attribute(d, "logicalScreenHeight"));
        }
        return n;
    }

    protected IIOMetadataNode getStandardDocumentNode() {
        IIOMetadataNode n = named("Document");
        if(nativeMetadataFormatName == GIF_STREAM) {
            value(n, "FormatVersion", attribute(find(root, "Version"), "value"));
            return n;
        }
        IIOMetadataNode time = nativeMetadataFormatName == PNG ? find(root, "tIME") : null;
        if(time == null) return null;
        IIOMetadataNode t = add(n, "ImageModificationTime", null);
        for(int i = 0; i < time.getAttributes().getLength(); i++)
            t.setAttribute(time.getAttributes().item(i).getNodeName(), time.getAttributes().item(i).getNodeValue());
        return n;
    }

    /** An entry; the names and values one after the other, null values are left out */
    private static void text(IIOMetadataNode to, String[] s) {
        IIOMetadataNode n = add(to, "TextEntry", null);
        for(int i = 0; i < s.length; i += 2) if(s[i + 1] != null) n.setAttribute(s[i], s[i + 1]);
    }

    protected IIOMetadataNode getStandardTextNode() {
        IIOMetadataNode n = named("Text");
        boolean png = nativeMetadataFormatName == PNG, jpeg = nativeMetadataFormatName == JPEG;
        String[] lists = png ? new String[] { "tEXt", "iTXt", "zTXt" } : new String[] { jpeg ? "markerSequence" : "CommentExtensions" };
        for(int i = 0; i < lists.length; i++) {
            Node list = find(root, lists[i]);
            for(Node e = list == null ? null : list.getFirstChild(); e != null; e = e.getNextSibling()) {
                if(i == 1) text(n, new String[] { "keyword", attribute(e, "keyword"), "value", attribute(e, "text"), "language", attribute(e, "languageTag"),
                    "compression", attribute(e, "compressionFlag").equals("TRUE") ? "zip" : "none" });
                else if(i == 2) text(n, new String[] { "keyword", attribute(e, "keyword"), "value", attribute(e, "text"), "compression", "zip" });
                else if(jpeg) {
                    if(e.getNodeName().equals("com")) text(n, new String[] { "keyword", "comment", "value", attribute(e, "comment") });
                }
                else text(n, new String[] { "keyword", png ? attribute(e, "keyword") : null, "value", attribute(e, "value"),
                    "encoding", "ISO-8859-1", "compression", "none" });
            }
        }
        return n.hasChildNodes() ? n : null;
    }

    protected IIOMetadataNode getStandardTransparencyNode() {
        IIOMetadataNode n = named("Transparency");
        if(nativeMetadataFormatName == PNG) {
            IIOMetadataNode c = find(root, "tRNS");
            boolean alpha = channels() == 2 || channels() == 4;
            value(n, "Alpha", alpha ? "nonpremultipled" : "none");      // (the spelling of the standard)
            if(c == null || c.getFirstChild() == null) return n;
            Node t = c.getFirstChild();
            if(isPalette()) add(n, "TransparentColor", null);
            else value(n, "TransparentColor", attribute(t, "gray").length() > 0 ? attribute(t, "gray") :
                attribute(t, "red") + " " + attribute(t, "green") + " " + attribute(t, "blue"));
            return n;
        }
        IIOMetadataNode g = nativeMetadataFormatName == GIF ? find(root, "GraphicControlExtension") : null;
        if(!attribute(g, "transparentColorFlag").equals("TRUE")) return null;
        value(n, "TransparentIndex", attribute(g, "transparentColorIndex"));
        return n;
    }
}
