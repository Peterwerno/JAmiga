/*
 * File:    ci/StartTest.java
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

/*
 * CI check for what the start-up work of round 11 changed: system
 * properties (no clone, setProperties(null) builds the defaults again),
 * encoding aliases (a table in EncodingManager instead of 60 properties),
 * the lazily made system class loader, and strings made by the VM.
 * Prints "ALL OK" when every check passes.
 */
import java.io.*;
public class StartTest {
    static int fails = 0;
    static void check(String what, boolean ok) { System.out.println((ok ? "ok   " : "FAIL ") + what); if (!ok) fails++; }
    /** Is ClassNotFoundException what comes for a class that is not there? */
    static boolean missing(String name, boolean withLoader, ClassLoader loader) {
        try {
            if (withLoader) Class.forName(name, true, loader); else Class.forName(name);
            return false;
        } catch (ClassNotFoundException e) { return true;
        } catch (Throwable e) { System.out.println("     " + e); return false; }
    }
    static class Context extends SecurityManager {
        Class[] get() { return get2(); }
        Class[] get2() { return getClassContext(); }
    }
    public static void main(String[] a) throws Exception {
        check("java.version", "1.4.2".equals(System.getProperty("java.version")));
        check("file.encoding", "8859_1".equals(System.getProperty("file.encoding")));
        check("gnu.cpu.endian", "big".equals(System.getProperty("gnu.cpu.endian")));
        check("path.separator", ",".equals(System.getProperty("path.separator")));
        System.setProperty("my.prop", "1");
        check("setProperty", "1".equals(System.getProperty("my.prop")));
        System.setProperties(null);
        check("setProperties(null) drops my.prop", System.getProperty("my.prop") == null);
        check("setProperties(null) keeps defaults", "1.4.2".equals(System.getProperty("java.version")) && "8859_1".equals(System.getProperty("file.encoding")));
        String[] encs = { "ISO-8859-1", "iso-8859-1", "ISO8859_1", "latin1", "iso-latin-1", "US-ASCII", "ascii", "UTF-8", "utf-8", "8859_1", "UTF8" };
        for (int i = 0; i < encs.length; i++) {
            try {
                byte[] b = "Gr\u00fc\u00dfe".getBytes(encs[i]);
                String back = new String(b, encs[i]);
                check("encoding " + encs[i] + " (" + b.length + " bytes)", back.equals("Gr\u00fc\u00dfe") || encs[i].toLowerCase().indexOf("ascii") >= 0);
            } catch (UnsupportedEncodingException e) { check("encoding " + encs[i] + ": " + e, false); }
        }
        try { "x".getBytes("no-such-enc"); check("unknown encoding throws", false); }
        catch (UnsupportedEncodingException e) { check("unknown encoding throws", true); }
        System.setProperty("gnu.java.io.encoding_scheme_alias.myenc", "8859_1");
        check("alias via property", new String("abc".getBytes("myenc"), "myenc").equals("abc"));
        ClassLoader sys = ClassLoader.getSystemClassLoader();
        check("system class loader", sys != null);
        check("main context loader", Thread.currentThread().getContextClassLoader() == sys);
        final ClassLoader[] t = new ClassLoader[1];
        Thread th = new Thread() { public void run() { t[0] = getContextClassLoader(); } };
        check("new thread context loader", th.getContextClassLoader() == sys);
        Thread.currentThread().setContextClassLoader(null);
        check("set context loader null", Thread.currentThread().getContextClassLoader() == null);
        check("app class loader", StartTest.class.getClassLoader() == sys);
        check("forName", Class.forName("java.util.Vector") != null);
        String[] none = { "Missing", "no.such.Name", "java.util.Missing" };
        for (int i = 0; i < none.length; i++) {
            check("forName " + none[i], missing(none[i], false, null));
            check("forName " + none[i] + ", boot loader", missing(none[i], true, null));
            check("forName " + none[i] + ", system loader", missing(none[i], true, sys));
        }
        Class[] ctx = new Context().get();
        check("class context", ctx.length == 3 && ctx[0] == Context.class && ctx[1] == Context.class && ctx[2] == StartTest.class);
        String s = "\u00e4bc\u4e2d" + 'x';
        check("string literal unicode", s.length() == 5 && s.charAt(3) == '\u4e2d');
        check("intern", "abc" == ("ab" + "c").intern());
        check("hashCode", "hello".hashCode() == 99162322);
        System.out.println(fails == 0 ? "ALL OK" : fails + " FAILED");
    }
}
