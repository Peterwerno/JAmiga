// Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
import java.io.*;
import java.nio.ByteBuffer;
import java.nio.charset.Charset;

/**
 * Text encodings by their names in String, InputStreamReader and
 * OutputStreamWriter. The output must be that of a JDK 8. "names", "streams
 * first step", "xml", "all first step": the tables of all of them as checksums,
 * "table name": the table of one.
 */
public class EncodingTest {
    static final String[] SETS = {
        "US-ASCII", "ISO-8859-1", "UTF-8", "UTF-16", "UTF-16BE", "UTF-16LE", "x-UTF-16LE-BOM",
        "windows-1250", "windows-1251", "windows-1252", "windows-1253", "windows-1254", "windows-1255",
        "windows-1256", "windows-1257", "windows-1258",
        "ISO-8859-2", "ISO-8859-3", "ISO-8859-4", "ISO-8859-5", "ISO-8859-6", "ISO-8859-7", "ISO-8859-8",
        "ISO-8859-9", "ISO-8859-13", "ISO-8859-15", "KOI8-R",
        "IBM424", "IBM437", "x-IBM737", "IBM775", "IBM850", "IBM852", "IBM855", "IBM857", "IBM860", "IBM861",
        "IBM862", "IBM863", "IBM864", "IBM865", "IBM866", "IBM869", "x-IBM874",
        "x-MacCentralEurope", "x-MacCroatian", "x-MacCyrillic", "x-MacDingbat", "x-MacGreek", "x-MacIceland",
        "x-MacRoman", "x-MacRomania", "x-MacSymbol", "x-MacThai", "x-MacTurkish" };
    static final String[] NAMES = {
        "ascii", "ASCII", "US-ASCII", "ISO646-US", "8859_1", "ISO8859_1", "ISO8859-1", "iso-8859-1", "latin1", "l1",
        "Cp819", "UTF8", "utf-8", "Utf-8", "Cp1252", "windows-1252", "Windows-1252", "cp1250", "Cp1251",
        "ISO8859_15", "ISO-8859-15", "iso8859-15", "8859_15", "ISO8859_2", "latin2", "latin5", "latin9",
        "ISO8859_9", "Cp850", "cp850", "IBM850", "ibm-850", "850", "Cp437", "KOI8_R", "koi8-r", "UTF-16", "utf-16",
        "UTF16", "UnicodeBig", "UnicodeBigUnmarked", "UnicodeLittleUnmarked", "UnicodeLittle", "UTF-16LE",
        "MacRoman", "x-MacRoman", "Cp874", "MS874", "cyrillic", "greek", "arabic", "hebrew",
        "nonsense", "", "UTF-7", "ISO-8859-99" };

    static String hex(byte[] b) {
        StringBuffer s = new StringBuffer();
        for (int i = 0; i < b.length; i++) s.append(Integer.toHexString(b[i] & 255 | 256).substring(1));
        return s.toString();
    }

    static String hex(String t) {
        StringBuffer s = new StringBuffer();
        for (int i = 0; i < t.length(); i++) {
            char c = t.charAt(i);
            if (c >= ' ' && c < 127) s.append(c);
            else s.append("\\u").append(Integer.toHexString(c | 0x10000).substring(1));
        }
        return s.toString();
    }

    static int sum(byte[] b) {
        int h = b.length;
        for (int i = 0; i < b.length; i++) h = 31 * h + b[i];
        return h;
    }

    static char[] chars() {
        // all but the halves of pairs
        char[] c = new char[0x10000 - 0x800 + 2];
        int n = 0;
        for (int i = 0; i < 0x10000; i++) if (i < 0xD800 || i >= 0xE000) c[n++] = (char) i;
        c[n++] = '\uD83D';
        c[n++] = '\uDE00';
        return c;
    }

    static byte[] bytes() {
        byte[] b = new byte[256];
        for (int i = 0; i < 256; i++) b[i] = (byte) i;
        return b;
    }

    static void all(int first, int step) throws Exception {
        String c = new String(chars());
        for (int i = first; i < SETS.length; i += step) {
            String n = SETS[i];
            // (the JDK writes the next line character of EBCDIC as line feed)
            if (n.equals("IBM424")) c = c.replace('\u0085', '?');
            Charset cs = Charset.forName(n);
            int all = 0, nio = 0;
            for (int k = 0; k < c.length(); k += 1024) {
                String part = c.substring(k, Math.min(c.length(), k + 1024));
                all = all * 31 + sum(part.getBytes(n));
                ByteBuffer b = cs.encode(part);
                byte[] d = new byte[b.remaining()];
                b.get(d);
                nio = nio * 31 + sum(d);
            }
            System.out.println(n + ": " + new String(bytes(), n).hashCode() + " " + all + " " + cs.name()
                + " " + cs.decode(ByteBuffer.wrap(bytes())).toString().hashCode() + " " + nio
                + " " + cs.newEncoder().canEncode('\u20ac'));
        }
    }

    static void table(String name) throws Exception {
        String t = new String(bytes(), name);
        for (int i = 0; i < t.length(); i++) System.out.println(Integer.toHexString(i) + " " + Integer.toHexString(t.charAt(i)));
        char[] c = chars();
        for (int i = 0; i < c.length - 2; i++) {
            byte[] b = String.valueOf(c[i]).getBytes(name);
            if (b.length != 1 || b[0] != '?') System.out.println("to " + Integer.toHexString(c[i]) + " " + hex(b));
        }
    }

    static void names() {
        String text = "A\u00e4\u20ac\u0416";
        for (int i = 0; i < NAMES.length; i++) {
            String s;
            try {
                s = hex(text.getBytes(NAMES[i]));
                s += " " + new InputStreamReader(new ByteArrayInputStream(new byte[0]), NAMES[i]).getEncoding();
                s += " " + new OutputStreamWriter(new ByteArrayOutputStream(), NAMES[i]).getEncoding();
                s += " " + hex(new String(new byte[] { 65, (byte) 0xE4, (byte) 0x80, 66 }, NAMES[i]));
            } catch (UnsupportedEncodingException e) { s = e.toString(); }
            catch (Exception e) { s = e.getClass().getName(); }
            System.out.println("\"" + NAMES[i] + "\": " + s);
        }
    }

    static String read(byte[] b, String name, int step) throws IOException {
        Reader r = new InputStreamReader(new ByteArrayInputStream(b), name);
        StringBuffer s = new StringBuffer();
        char[] c = new char[step + 2];
        for (int n; (n = step == 0 ? r.read() : r.read(c, 1, step)) >= 0; )
            if (step == 0) s.append((char) n);
            else s.append(c, 1, n);
        r.close();
        return s.toString();
    }

    static void streams(int first, int by) throws Exception {
        String text = "Gr\u00fc\u00dfe \u20ac 5 \u0416\uD83D\uDE00\u4e2d.\r\n";
        StringBuffer b = new StringBuffer();
        for (int i = 0; i < 300; i++) b.append(text).append(i);
        String big = b.toString();
        String[] sets = { "UTF-8", "UTF-16", "UTF-16LE", "UTF-16BE", "UnicodeLittle", "windows-1252", "ISO-8859-15", "Cp850", "US-ASCII", "KOI8-R" };
        for (int i = first; i < sets.length; i += by) {
            ByteArrayOutputStream out = new ByteArrayOutputStream();
            Writer w = new OutputStreamWriter(out, sets[i]);
            // in pieces, and pairs in two
            // (without Unicode only one "?" for a pair that comes in two pieces: not here)
            if (sets[i].equals("US-ASCII")) w.write(big);
            else for (int k = 0; k < big.length(); k += 7) w.write(big, k, Math.min(7, big.length() - k));
            w.write("\uD83D\uDE01");
            w.close();
            byte[] data = out.toByteArray();
            String back = read(data, sets[i], 1000);
            System.out.println(sets[i] + ": " + data.length + " bytes " + sum(data) + ", back " + back.hashCode()
                + " " + (back.equals(big + "\uD83D\uDE01")) + " " + hex(back.substring(0, 20)));
            for (int step = 0; step < 6; step++)
                if (! read(data, sets[i], step).equals(back)) System.out.println("  different in steps of " + step);
            if (i < 1 || i > 4) if (! new String(data, sets[i]).equals(back)) System.out.println("  String is different");
        }
        BufferedReader lines = new BufferedReader(new InputStreamReader(new ByteArrayInputStream("a\n\u00e4\r\n\u20ac".getBytes("Cp1252")), "Cp1252"));
        for (String s; (s = lines.readLine()) != null; ) System.out.println("line " + hex(s));
    }

    static void wrong() throws Exception {
        String[] bad = { "80", "c0af", "c3", "e4", "e482", "e4b8ad", "41e442", "41e48242", "eda080", "edbfbf", "f09f9880",
            "f09f98", "f09f9841", "f09f41", "f041", "f4908080", "f5808080", "f8888080", "ff", "c241", "e08080", "e0a080",
            "efbbbf41", "f0808080", "c3a4c3", "e282ace2", "f09f9880f09f98", "f09f98c3a4" };
        for (int i = 0; i < bad.length; i++) {
            byte[] b = new byte[bad[i].length() / 2];
            for (int k = 0; k < b.length; k++) b[k] = (byte) Integer.parseInt(bad[i].substring(2 * k, 2 * k + 2), 16);
            String s = new String(b, "UTF-8");
            System.out.println(bad[i] + ": " + hex(s));
            String nio = Charset.forName("UTF-8").decode(ByteBuffer.wrap(b)).toString();
            if (! nio.equals(s)) System.out.println("  Charset: " + hex(nio));
            for (int step = 0; step < 4; step++)
                if (! read(b, "UTF-8", step).equals(s)) System.out.println("  reader, " + step + ": " + hex(read(b, "UTF-8", step)));
        }
        String[] half = { "\uD83D", "\uDE00", "a\uD83Db", "a\uDE00\uD83Db", "\uD83D\uDE00" };
        for (int i = 0; i < half.length; i++)
            System.out.println(hex(half[i]) + ": " + hex(half[i].getBytes("UTF-8")));
        String[] mark = { "feff0041", "fffe4100", "00410042", "0041d83d", "00" };
        String[] sets = { "UTF-16", "UTF-16BE", "UTF-16LE", "UnicodeBig" };
        for (int i = 0; i < mark.length; i++) {
            byte[] b = new byte[mark[i].length() / 2];
            for (int k = 0; k < b.length; k++) b[k] = (byte) Integer.parseInt(mark[i].substring(2 * k, 2 * k + 2), 16);
            for (int k = 0; k < sets.length; k++)
                System.out.println(sets[k] + " " + mark[i] + ": " + hex(new String(b, sets[k])));
        }
    }

    /** Documents in several encodings, read by both parsers */
    static void xml() throws Exception {
        String[] n = { "windows-1252", "ISO-8859-15", "UTF-16", "UTF-16BE", "UTF-16LE", "UTF-8", "IBM850",
            "ISO-8859-1", "US-ASCII", "KOI8-R", "nonsense" };
        for (int i = 0; i < n.length; i++) {
            String x = "<?xml version=\"1.0\" encoding=\"" + n[i] + "\"?>\n<a t=\"\u00e4\">Gr\u00fc\u00dfe \u20ac \u0416</a>";
            byte[] b = x.getBytes(n[i].equals("nonsense") ? "UTF-8" : n[i]);
            final StringBuffer sax = new StringBuffer();
            String s;
            try {
                org.w3c.dom.Element e = javax.xml.parsers.DocumentBuilderFactory.newInstance().newDocumentBuilder()
                    .parse(new ByteArrayInputStream(b)).getDocumentElement();
                javax.xml.parsers.SAXParserFactory.newInstance().newSAXParser().parse(new ByteArrayInputStream(b),
                    new org.xml.sax.helpers.DefaultHandler() {
                        public void characters(char[] c, int o, int l) { sax.append(c, o, l); }
                    });
                s = hex(e.getAttribute("t") + "|" + e.getFirstChild().getNodeValue() + "|" + sax);
            } catch (Exception e) {
                s = e instanceof org.xml.sax.SAXException || e instanceof IOException ? "refused" : e.toString();
            }
            System.out.println(n[i] + ": " + s);
        }
    }

    public static void main(String[] args) throws Exception {
        // (in parts: vamos has little memory and does not get all of it back)
        if (args[0].equals("table")) table(args[1]);
        else if (args[0].equals("all")) all(Integer.parseInt(args[1]), Integer.parseInt(args[2]));
        else if (args[0].equals("streams")) streams(Integer.parseInt(args[1]), Integer.parseInt(args[2]));
        else if (args[0].equals("xml")) xml();
        else {
            names();
            wrong();
        }
    }
}
