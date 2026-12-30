/*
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
 */

import java.io.*;
import java.net.*;

/**
 * URLs with "ftp:" and "mailto:". The output must be that of a JDK 8. With
 * a port also the connections, with ci/ftpserver.py; with "mail" mailto:, too
 * (always port 25).
 */
public class UrlTest {

    static void parts(String s) {
        try {
            URL u = new URL(s);
            System.out.println(u + " | " + u.getProtocol() + " | " + u.getHost() + " | " + u.getPort() + " " + u.getDefaultPort()
                + " | " + u.getFile() + " | " + u.getPath() + " | " + u.getQuery() + " | " + u.getRef() + " | " + u.getUserInfo());
            System.out.println("  " + u.equals(new URL(u.toExternalForm())) + " " + (u.hashCode() == new URL(s).hashCode()));
        } catch (MalformedURLException e) {
            System.out.println(s + " " + e);
        }
    }

    static String kind(Exception e) {
        // (the JDK has classes of its own for a wrong password)
        return e instanceof FileNotFoundException ? "FileNotFoundException"
            : e instanceof IOException ? "IOException" : e.toString();
    }

    static void read(String s) {
        System.out.print(s + ": ");
        try {
            URLConnection c = new URL(s).openConnection();
            c.setUseCaches(false);
            InputStream in = c.getInputStream();
            int n = 0, sum = 0, b;
            StringBuffer text = new StringBuffer();
            byte[] buffer = new byte[3000];
            while ((b = in.read(buffer)) > 0) {
                for (int i = 0; i < b; i++) sum = sum * 31 + buffer[i];
                n += b;
                if (n < 2000) text.append(new String(buffer, 0, b, "ISO-8859-1"));
            }
            in.close();
            System.out.println(n + " bytes, " + sum + (s.endsWith(".txt") ? ", " + c.getContentType() : ""));
            if (n < 2000) System.out.println(text);
        } catch (Exception e) {
            System.out.println(kind(e));
        }
    }

    static void write(String s, byte[] b, boolean output) {
        System.out.print("write " + s + " " + b.length + ": ");
        try {
            URLConnection c = new URL(s).openConnection();
            if (output) c.setDoOutput(true);
            OutputStream out = c.getOutputStream();
            out.write(b);
            out.close();
            System.out.println("ok");
        } catch (Exception e) {
            System.out.println(kind(e));
        }
    }

    public static void main(String[] args) throws Exception {
        String[] urls = { "ftp://ftp.example.org/pub/a.txt", "ftp://user:pass@host:2121/x/y;type=a", "ftp://host", "ftp://host/",
            "ftp://host/a/../b/./c?q=1#r", "mailto:peter@example.org", "mailto:a@b.c?subject=Hello%20you&body=x",
            "mailto:", "mailto:  ", "MailTo:x@y", "ftp:relative" };
        for (int i = 0; i < urls.length; i++) parts(urls[i]);
        System.out.println(new URL(new URL("ftp://u@host/dir/file"), "other"));
        System.out.println(new URL(new URL("ftp://u@host/dir/file"), "/other"));
        System.out.println(new URL(new URL("http://host/dir/file"), "mailto:x@y"));
        System.out.println(new URL("mailto:x@y").openConnection().getURL());
        try {
            new URL("mailto:x@y").openConnection().getInputStream();
        } catch (UnknownServiceException e) { System.out.println("no input"); }
        if (args.length > 0) {
            String port = args[0], h = "ftp://127.0.0.1:" + port + "/", own = "ftp://peter:a%3Ab%40c@127.0.0.1:" + port + "/";
            read(h + "pub/readme.txt");
            read(h + "pub/big.bin");
            read(h + "pub/with%20space%231.txt");
            read(h + "pub/");
            read(h + "pub");
            read(h + "pub/;type=d");
            read(h + "pub/readme.txt;type=a");
            read(h + "pub/empty/");
            read(h + "pub/none.txt");
            read(own + "own.txt");
            read(own + "%2Fpub/readme.txt");
            read("ftp://peter:wrong@127.0.0.1:" + port + "/own.txt");
            read("ftp://127.0.0.1:1/x");
            write(own + "new.txt", "new\nfile".getBytes(), true);
            read(own + "new.txt");
            write(own + "text.txt;type=a", "a\nb\n\n".getBytes(), true);
            read(own + "text.txt");
            read(own + "text.txt;type=a");
            write(own + "new.txt", new byte[10], false);
            write(h + "pub/new.txt", new byte[10], true);
            write(own + "large", new byte[70000], true);
            read(own + "large");
            if (args.length > 1) {
                System.setProperty("mail.host", "127.0.0.1");
                System.setProperty("user.fromaddr", "me@amiga");
                write("mailto:peter@example.org", "Subject: Hello\n\nText\n.dot\r\n..\nend".getBytes(), true);
                read(h + "pub/mail");
                write("mailto:nobody@example.org", new byte[1], true);
            }
        }
        System.out.println("end");
        if (args.length > 0) System.exit(0);
    }
}
