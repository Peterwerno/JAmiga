/*
 * GIFReader.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.imageio;

import java.awt.image.IndexColorModel;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.util.ArrayList;
import javax.imageio.IIOException;
import javax.imageio.metadata.IIOMetadata;
import javax.imageio.metadata.IIOMetadataNode;
import javax.imageio.spi.ImageReaderSpi;

/** GIF with all pictures of an animation, each as it is in the file */
final class GIFReader extends Reader {
    private static final class Frame {
        int extensions;                 // the first block that belongs to it
        int at;                         // the picture itself (after the comma)
        int transparent = -1;
        IndexColorModel palette;
    }

    private final ArrayList frames = new ArrayList(4);

    GIFReader(ImageReaderSpi spi) {
        super(spi);
    }

    void clear() {
        frames.clear();
    }

    private Frame frame(int i) {
        return (Frame)frames.get(i);
    }

    private static int colours(int flags) {
        return (flags & 128) == 0 ? 0 : 2 << (flags & 7);
    }

    /** Behind the data blocks at this place */
    private int skip(int at) throws IOException {
        int n;
        while((n = get(at)) != 0) at += n + 1;
        return at + 1;
    }

    void parse() throws IOException {
        frames.clear();
        if(!Formats.is(Formats.GIF, data, length)) throw new IIOException("Bad GIF signature!");
        int at = 13 + 3 * colours(get(10));
        Frame f = new Frame();
        f.extensions = at;
        try {
            while(true) {
                int type = get(at);
                if(type == 0x21) {
                    if(get(at + 1) == 0xF9 && get(at + 2) >= 4 && (get(at + 3) & 1) != 0) f.transparent = get(at + 6);
                    at = skip(at + 2);
                }
                else if(type == ',') {
                    f.at = at + 1;
                    checkSize(little16(at + 5), little16(at + 7));
                    at += 11 + 3 * colours(get(at + 9));
                    frames.add(f);
                    at = skip(at);
                    f = new Frame();
                    f.extensions = at;
                }
                else break;             // ";"
            }
        }
        catch(IIOException e) {
            // Show what is there
            if(frames.isEmpty()) throw e;
        }
        if(frames.isEmpty()) throw new IIOException("No image in the file");
    }

    int images() {
        return frames.size();
    }

    int width(int index) {
        int at = frame(index).at;
        return data[at + 4] & 255 | (data[at + 5] & 255) << 8;
    }

    int height(int index) {
        int at = frame(index).at;
        return data[at + 6] & 255 | (data[at + 7] & 255) << 8;
    }

    int kind(int index) {
        return INDEX;
    }

    IndexColorModel palette(int index) {
        Frame f = frame(index);
        if(f.palette != null) return f.palette;
        int local = colours(data[f.at + 8]), n = local > 0 ? local : colours(data[10]), from = local > 0 ? f.at + 9 : 13;
        int size = Math.max(n, 2);
        if(f.transparent >= size) size = 256;
        byte[] r = new byte[size], g = new byte[size], b = new byte[size];
        for(int i = 0; i < n && from + 3 * i + 2 < length; i++) {
            r[i] = data[from + 3 * i];
            g[i] = data[from + 3 * i + 1];
            b[i] = data[from + 3 * i + 2];
        }
        if(n == 0) r[1] = g[1] = b[1] = -1;
        return f.palette = f.transparent < 0 ? new IndexColorModel(8, size, r, g, b) : new IndexColorModel(8, size, r, g, b, f.transparent);
    }

    /* ----- LZW ----- */

    void decode(int index, Rows rows) throws IOException {
        Frame f = frame(index);
        int w = width(index), h = height(index), flags = data[f.at + 8];
        int at = f.at + 9 + 3 * colours(flags), max = palette(index).getMapSize();
        int first = get(at++), clear = 1 << first, limit = 4096;
        if(first < 1 || first > 11) throw new IIOException("Bad LZW code size");
        // Each code is the code before it and one more byte
        short[] before = new short[limit];
        byte[] last = new byte[limit], stack = new byte[limit + 1], row = new byte[w];
        for(int i = 0; i < clear; i++) last[i] = (byte)i;
        int width = first + 1, next = clear + 2, old = -1, start = 0;
        int bits = 0, have = 0, block = 0;
        int x = 0, y = 0, pass = 0, done = 0, step = (flags & 64) != 0 ? 8 : 1;
        boolean check = max < 256;
        byte[] data = this.data;
        while(done < h) {
            while(have < width) {
                if(block == 0) {
                    if(at >= length || (block = data[at++] & 255) == 0) {
                        warn("The picture is not complete");
                        return;
                    }
                }
                if(at >= length) {
                    warn("The picture is not complete");
                    return;
                }
                bits |= (data[at++] & 255) << have;
                have += 8;
                block--;
            }
            int code = bits & (1 << width) - 1;
            bits >>>= width;
            have -= width;
            if(code == clear) {
                width = first + 1;
                next = clear + 2;
                old = -1;
                continue;
            }
            if(code == clear + 1) {
                warn("The picture is not complete");
                return;
            }
            int c = code, n = 0;
            if(old < 0) {
                if(code >= clear) throw new IIOException("Bad LZW code");
            }
            else if(code >= next) {
                if(code > next) throw new IIOException("Bad LZW code");
                stack[n++] = (byte)start;
                c = old;
            }
            while(c > clear) {
                stack[n++] = last[c];
                c = before[c];
            }
            start = c;
            stack[n++] = (byte)c;
            if(old >= 0 && next < limit) {
                before[next] = (short)old;
                last[next++] = (byte)start;
                if(next == 1 << width && width < 12) width++;
            }
            old = code;
            while(n > 0) {
                row[x++] = stack[--n];
                if(x < w) continue;
                x = 0;
                if(rows.wants(y)) {
                    if(check) for(int i = 0; i < w; i++) if((row[i] & 255) >= max) row[i] = 0;
                    rows.row(y, row, 0);
                }
                if(++done == h || aborted()) return;
                if((done & 15) == 0) progress(done, h);
                y += step;
                while(y >= h) {
                    // Interlaced: the rows 0, 8.., 4, 12.., 2, 6.., 1, 3..
                    pass++;
                    y = 8 >> pass;
                    step = 16 >> pass;
                }
            }
        }
    }

    /* ----- metadata ----- */

    private void table(IIOMetadataNode n, int at, int size) throws IOException {
        for(int i = 0; i < size; i++) Meta.add(n, "ColorTableEntry", "index=" + i + "|red=" + get(at + 3 * i) +
            "|green=" + get(at + 3 * i + 1) + "|blue=" + get(at + 3 * i + 2));
    }

    IIOMetadata streamMetadata() throws IOException {
        Meta m = new Meta(Meta.GIF_STREAM, true);
        Meta.value(m.root, "Version", new String(data, 3, 3, "ISO-8859-1"));
        int flags = get(10), size = colours(flags);
        Meta.add(m.root, "LogicalScreenDescriptor", "logicalScreenWidth=" + little16(6) + "|logicalScreenHeight=" + little16(8) +
            "|colorResolution=" + ((flags >> 4 & 7) + 1) + "|pixelAspectRatio=" + get(12));
        if(size > 0) table(Meta.add(m.root, "GlobalColorTable", "sizeOfGlobalColorTable=" + size + "|backgroundColorIndex=" + get(11) +
            "|sortFlag=" + Meta.truth((flags & 8) != 0)), 13, size);
        return m;
    }

    private static final String[] DISPOSAL = { "none", "doNotDispose", "restoreToBackgroundColor", "restoreToPrevious",
        "undefinedDisposalMethod4", "undefinedDisposalMethod5", "undefinedDisposalMethod6", "undefinedDisposalMethod7" };

    private byte[] blocks(int at) throws IOException {
        ByteArrayOutputStream o = new ByteArrayOutputStream();
        int n;
        while((n = get(at)) != 0) {
            o.write(data, at + 1, n);
            at += n + 1;
        }
        return o.toByteArray();
    }

    IIOMetadata metadata(int index) throws IOException {
        Meta m = new Meta(Meta.GIF, true);
        Frame f = frame(index);
        int flags = get(f.at + 8), size = colours(flags);
        Meta.add(m.root, "ImageDescriptor", "imageLeftPosition=" + little16(f.at) + "|imageTopPosition=" + little16(f.at + 2) +
            "|imageWidth=" + width(index) + "|imageHeight=" + height(index) + "|interlaceFlag=" + Meta.truth((flags & 64) != 0));
        if(size > 0) table(Meta.add(m.root, "LocalColorTable", "sizeOfLocalColorTable=" + size + "|sortFlag=" + Meta.truth((flags & 32) != 0)), f.at + 9, size);
        IIOMetadataNode application = null, comments = null;
        for(int at = f.extensions; get(at) == 0x21; at = skip(at + 2)) {
            int type = get(at + 1);
            if(type == 0xF9 && get(at + 2) >= 4) {
                int b = get(at + 3);
                Meta.add(m.root, "GraphicControlExtension", "disposalMethod=" + DISPOSAL[b >> 2 & 7] + "|userInputFlag=" + Meta.truth((b & 2) != 0) +
                    "|transparentColorFlag=" + Meta.truth((b & 1) != 0) + "|delayTime=" + little16(at + 4) + "|transparentColorIndex=" + get(at + 6));
            }
            else if(type == 0xFF && get(at + 2) == 11) {
                if(application == null) application = new IIOMetadataNode("ApplicationExtensions");
                IIOMetadataNode e = Meta.add(application, "ApplicationExtension", null);
                e.setAttribute("applicationID", new String(data, at + 3, 8, "ISO-8859-1"));
                e.setAttribute("authenticationCode", new String(data, at + 11, 3, "ISO-8859-1"));
                e.setUserObject(blocks(at + 14));
            }
            else if(type == 0xFE) {
                if(comments == null) comments = new IIOMetadataNode("CommentExtensions");
                Meta.value(comments, "CommentExtension", new String(blocks(at + 2), "ISO-8859-1"));
            }
        }
        if(application != null) m.root.appendChild(application);
        if(comments != null) m.root.appendChild(comments);
        return m;
    }
}
