/*
 * AdressServer.java - gives the addresses of a file to other programs and
 * computers: a small LDAP server that can only be read (ServerSocket,
 * a protocol of bytes).
 *
 * Java 1.4 source level. Needs a TCP/IP stack (bsdsocket.library).
 *
 *   java AdressServer [<file of Adressen> [<port>]]
 *
 * Try it with the example LdapSuche, or on another computer with
 *   ldapsearch -x -H ldap://<address of the Amiga>:3890 -b o=JAmiga "(cn=*amiga*)"
 *
 * Everybody in the net can read the addresses. Ctrl-C ends it, or Break
 * <number> if it was started with Run.
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

import java.io.BufferedInputStream;
import java.io.BufferedReader;
import java.io.ByteArrayOutputStream;
import java.io.EOFException;
import java.io.FileInputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.net.InetAddress;
import java.net.ServerSocket;
import java.net.Socket;
import java.util.ArrayList;
import java.util.Iterator;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.StringTokenizer;

public class AdressServer extends Thread {
    static final String TOP = "o=JAmiga", PEOPLE = "ou=Adressen," + TOP;
    static final int LARGEST = 100000;

    /** What a server answers (RFC 2251, 4.1.10) */
    static final int OK = 0, PROTOCOL_ERROR = 2, TOO_MANY = 4, NO_SUCH_OBJECT = 32, UNWILLING = 53;

    /** Name of the entry, then a Map: attribute in small letters, String[] with its name and the values */
    final Map entries;
    final Socket socket;

    AdressServer(Map entries, Socket socket) {
        this.entries = entries;
        this.socket = socket;
    }

    public static void main(String[] args) throws IOException {
        String file = args.length > 0 ? args[0] : "freunde.txt";
        int port = args.length > 1 ? Integer.parseInt(args[1]) : 3890;
        ServerSocket server;
        Map entries;
        try {
            entries = read(file);
            server = new ServerSocket(port);
        } catch (IOException e) {
            System.out.println("Fehler: " + e);
            return;
        }
        System.out.println(entries.size() - 3 + " Adressen aus " + file);
        System.out.println("Adresse: ldap://" + InetAddress.getLocalHost().getHostAddress() + ":" + port + "/" + TOP);
        System.out.println("Auf diesem Amiga: Execute LdapSuche ldap://127.0.0.1:" + port + "/" + TOP + " Amiga");
        System.out.println("Ctrl-C beendet ihn. Wurde er mit Run gestartet: Status zeigt seine Nummer,");
        System.out.println("und Break <Nummer> beendet ihn.");
        serve(server, entries);
    }

    static void serve(ServerSocket server, Map entries) throws IOException {
        for (;;)
            new AdressServer(entries, server.accept()).start();
    }

    // --- the addresses ---

    static void put(Map entry, String name, String value) {
        if (value.length() > 0) entry.put(name.toLowerCase(), new String[] { name, value });
    }

    static Map entry(Map all, String dn, String kind) {
        Map m = new LinkedHashMap();
        put(m, "objectClass", kind);
        all.put(dn, m);
        return m;
    }

    /** One address in each line: name, street, place and telephone with tabs between them */
    static Map read(String file) throws IOException {
        Map all = new LinkedHashMap();
        put(entry(all, "", "top"), "namingContexts", TOP);
        put(entry(all, TOP, "organization"), "o", "JAmiga");
        put(entry(all, PEOPLE, "organizationalUnit"), "ou", "Adressen");
        BufferedReader in = new BufferedReader(new InputStreamReader(new FileInputStream(file), "ISO-8859-1"));
        try {
            for (String line; (line = in.readLine()) != null;) {
                String[] f = line.split("\t", -1);
                String name = f[0].trim();
                if (name.length() == 0) continue;
                StringBuffer dn = new StringBuffer("cn=");
                for (int i = 0; i < name.length(); i++) {
                    if (",+\"\\<>;=#".indexOf(name.charAt(i)) >= 0) dn.append('\\');
                    dn.append(name.charAt(i));
                }
                Map m = entry(all, dn + "," + PEOPLE, "inetOrgPerson");
                put(m, "cn", name);
                put(m, "sn", name.substring(name.lastIndexOf(' ') + 1));
                if (f.length > 1) put(m, "street", f[1]);
                if (f.length > 2) {
                    int space = f[2].indexOf(' ');
                    if (space > 0 && Character.isDigit(f[2].charAt(0))) put(m, "postalCode", f[2].substring(0, space));
                    put(m, "l", f[2].substring(space + 1));
                }
                if (f.length > 3) put(m, "telephoneNumber", f[3]);
            }
        } finally {
            in.close();
        }
        return all;
    }

    // --- one connection ---

    public void run() {
        try {
            socket.setSoTimeout(600000);
            InputStream in = new BufferedInputStream(socket.getInputStream());
            while (answer(message(in))) ;
        } catch (EOFException e) {
            // the other side has gone
        } catch (IOException e) {
            System.out.println("Abgebrochen: " + e);
        } catch (IndexOutOfBoundsException e) {
            System.out.println("Abgebrochen: kein LDAP");
        } finally {
            try { socket.close(); } catch (IOException e) { }
        }
    }

    static int next(InputStream in) throws IOException {
        int c = in.read();
        if (c < 0) throw new EOFException();
        return c;
    }

    /** Everything in LDAP is a kind (one byte), a length and that many bytes */
    static Part message(InputStream in) throws IOException {
        if (next(in) != 0x30) throw new IOException("kein LDAP");
        int length = next(in);
        if (length >= 0x80) {
            int n = length & 0x7f;
            length = 0;
            while (--n >= 0 && length <= LARGEST) length = length << 8 | next(in);
        }
        if (length > LARGEST) throw new IOException("zu lang");
        byte[] b = new byte[length];
        for (int pos = 0, n; pos < length; pos += n)
            if ((n = in.read(b, pos, length - pos)) < 0) throw new EOFException();
        return new Part(0x30, b, 0, length);
    }

    /** A piece of a message */
    static class Part {
        final int kind, end;
        final byte[] b;
        int pos;

        Part(int kind, byte[] b, int pos, int end) {
            if (end > b.length || end < pos) throw new IndexOutOfBoundsException();
            this.kind = kind;
            this.b = b;
            this.pos = pos;
            this.end = end;
        }

        boolean more() {
            return pos < end;
        }

        Part next() {
            int kind = b[pos++] & 255, length = b[pos++] & 255;
            if (length >= 0x80) {
                int n = length & 0x7f;
                if (n > 4) throw new IndexOutOfBoundsException();
                for (length = 0; --n >= 0;) length = length << 8 | b[pos++] & 255;
            }
            if (length < 0 || length > end - pos) throw new IndexOutOfBoundsException();
            Part p = new Part(kind, b, pos, pos + length);
            pos += length;
            return p;
        }

        int number() {
            int n = 0;
            for (int i = pos; i < end; i++) n = n << 8 | b[i] & 255;
            return n;
        }

        String text() throws IOException {
            return new String(b, pos, end - pos, "UTF-8");
        }
    }

    static byte[] part(int kind, byte[] content) {
        ByteArrayOutputStream b = new ByteArrayOutputStream(content.length + 4);
        b.write(kind);
        if (content.length >= 0x80) {
            b.write(0x83);
            b.write(content.length >> 16);
            b.write(content.length >> 8);
        }
        b.write(content.length);
        b.write(content, 0, content.length);
        return b.toByteArray();
    }

    static byte[] text(String s) throws IOException {
        return part(4, s.getBytes("UTF-8"));
    }

    static byte[] number(int kind, int n) {
        return part(kind, new byte[] { (byte) (n >> 24), (byte) (n >> 16), (byte) (n >> 8), (byte) n });
    }

    void send(int id, int kind, byte[] content) throws IOException {
        ByteArrayOutputStream b = new ByteArrayOutputStream();
        b.write(number(2, id));
        b.write(part(kind, content));
        socket.getOutputStream().write(part(0x30, b.toByteArray()));
    }

    void result(int id, int kind, int code, String why) throws IOException {
        ByteArrayOutputStream b = new ByteArrayOutputStream();
        b.write(part(10, new byte[] { (byte) code }));
        b.write(text(""));
        b.write(text(why));
        send(id, kind, b.toByteArray());
    }

    /** Is there more to come? */
    boolean answer(Part message) throws IOException {
        int id = message.next().number();
        Part p = message.next();
        switch (p.kind) {
        case 0x60:                      // login: everybody may read
            result(id, 0x61, OK, "");
            return true;
        case 0x42:                      // the end
            return false;
        case 0x50:                      // "never mind": it is finished already
            return true;
        case 0x63:
            search(id, p);
            return true;
        case 0x77:
            result(id, 0x78, PROTOCOL_ERROR, "Das kann dieser Server nicht");
            return true;
        default:                        // changes
            result(id, p.kind == 0x4a ? 0x6b : p.kind + 1, UNWILLING, "Dieser Server ist nur zum Lesen");
            return true;
        }
    }

    // --- searching ---

    /** So that names can be compared */
    static String simple(String dn) {
        StringBuffer b = new StringBuffer();
        for (StringTokenizer t = new StringTokenizer(dn.toLowerCase(), ",=", true); t.hasMoreTokens();)
            b.append(t.nextToken().trim());
        return b.toString();
    }

    void search(int id, Part p) throws IOException {
        String base = simple(p.next().text());
        int scope = p.next().number();
        p.next();                       // aliases: there are none
        int most = p.next().number();
        p.next();                       // time
        boolean namesOnly = p.next().number() != 0;
        Part filter = p.next(), wanted = p.next();
        List names = new ArrayList();
        while (wanted.more()) names.add(wanted.next().text().toLowerCase());
        System.out.println(socket.getInetAddress().getHostAddress() + "  sucht in \"" + base + "\"");

        boolean there = false;
        int found = 0;
        for (Iterator i = entries.entrySet().iterator(); i.hasNext();) {
            Map.Entry e = (Map.Entry) i.next();
            String dn = (String) e.getKey(), s = simple(dn);
            boolean same = s.equals(base);
            there |= same;
            boolean below = s.length() > 0 && (base.length() == 0 || s.endsWith("," + base));
            // The part of the name that is not the base: one level has no "," in it
            boolean child = below && s.lastIndexOf(',', s.length() - base.length() - 2) < 0;
            if (!(scope == 0 ? same : scope == 1 ? child : same && base.length() > 0 || below)) continue;
            Map entry = (Map) e.getValue();
            if (!matches(filter, entry)) continue;
            if (most > 0 && found == most) {
                result(id, 0x65, TOO_MANY, "");
                return;
            }
            found++;
            ByteArrayOutputStream all = new ByteArrayOutputStream();
            for (Iterator j = entry.entrySet().iterator(); j.hasNext();) {
                Map.Entry a = (Map.Entry) j.next();
                if (names.size() > 0 && !names.contains("*") && !names.contains(a.getKey())) continue;
                String[] v = (String[]) a.getValue();
                ByteArrayOutputStream one = new ByteArrayOutputStream();
                one.write(text(v[0]));
                one.write(part(0x31, namesOnly ? new byte[0] : text(v[1])));
                all.write(part(0x30, one.toByteArray()));
            }
            ByteArrayOutputStream b = new ByteArrayOutputStream();
            b.write(text(dn));
            b.write(part(0x30, all.toByteArray()));
            send(id, 0x64, b.toByteArray());
        }
        result(id, 0x65, there ? OK : NO_SUCH_OBJECT, "");
    }

    static boolean matches(Part f, Map entry) throws IOException {
        f = new Part(f.kind, f.b, f.pos, f.end);        // (it is read again for the next entry)
        switch (f.kind) {
        case 0xa0:                      // and
            while (f.more()) if (!matches(f.next(), entry)) return false;
            return true;
        case 0xa1:                      // or
            while (f.more()) if (matches(f.next(), entry)) return true;
            return false;
        case 0xa2:                      // not
            return !matches(f.next(), entry);
        case 0x87:                      // is there
            return entry.containsKey(f.text().toLowerCase());
        }
        String[] v = (String[]) entry.get(f.next().text().toLowerCase());
        if (v == null) return false;
        String value = v[1].toLowerCase();
        Part what = f.next();
        switch (f.kind) {
        case 0xa3:                      // =
        case 0xa8:                      // ~=
            return value.equals(what.text().toLowerCase());
        case 0xa5:                      // >=
            return value.compareTo(what.text().toLowerCase()) >= 0;
        case 0xa6:                      // <=
            return value.compareTo(what.text().toLowerCase()) <= 0;
        case 0xa4:                      // with *: start, pieces, end
            int pos = 0;
            while (what.more()) {
                Part piece = what.next();
                String s = piece.text().toLowerCase();
                if (piece.kind == 0x82) return value.length() - s.length() >= pos && value.endsWith(s);
                int at = piece.kind == 0x80 ? value.startsWith(s) ? 0 : -1 : value.indexOf(s, pos);
                if (at < 0) return false;
                pos = at + s.length();
            }
            return true;
        }
        return false;
    }
}
