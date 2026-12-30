/*
 * Holen.java - fetches a web page or a file with java.net.URL.
 *
 * Java 1.4 source level. Needs a TCP/IP stack (bsdsocket.library). With
 * https the first connection to a server takes a few seconds more; the
 * clock of the Amiga must be right.
 *
 *   java Holen <address> [<file>]
 *
 * Without a file the text is printed.
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.HttpURLConnection;
import java.net.MalformedURLException;
import java.net.URL;

public class Holen {
    /** The texts in the language of the user, examples/texte */
    static final Texte T = new Texte("Holen");
    public static void main(String[] args) throws IOException {
        if (args.length < 1) {
            System.out.println(T.get("usage"));
            return;
        }
        try {
            fetch(args[0].indexOf(":/") < 0 ? "http://" + args[0] : args[0], args.length > 1 ? args[1] : null);
        } catch (MalformedURLException e) {
            System.out.println(T.get("badAddress", e.getMessage()));
        } catch (IOException e) {
            System.out.println(T.get("error", e));
        }
    }

    static void fetch(String address, String file) throws IOException {
        long start = System.currentTimeMillis();
        HttpURLConnection c = (HttpURLConnection) new URL(address).openConnection();
        int code = c.getResponseCode();
        System.out.println(c.getURL() + ": " + code + " " + c.getResponseMessage() + ", " + c.getContentType());
        if (code >= 300 && code < 400) {
            System.out.println(T.get("goesOn", c.getHeaderField("Location")));
            return;
        }
        InputStream in = code >= 400 ? c.getErrorStream() : c.getInputStream();
        if (in == null) return;
        OutputStream out = file == null ? (OutputStream) System.out : new FileOutputStream(file);
        byte[] buffer = new byte[4096];
        int all = 0, n;
        while ((n = in.read(buffer)) > 0) {
            out.write(buffer, 0, n);
            all += n;
        }
        in.close();
        if (file != null) out.close();
        else System.out.println();
        System.out.println(T.get("done", "" + all, "" + (System.currentTimeMillis() - start))
                + (file == null ? "" : T.get("saved", file)));
    }
}
