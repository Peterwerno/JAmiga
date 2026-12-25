/*
 * File:    ci/PathTest.java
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

import java.io.*;

/**
 * "." and ".." in paths, which AmigaDOS does not know. Makes the drawer
 * pathtest in the current directory (or in args[0]) and removes it again.
 * The output must be the same as with the JDK.
 */
public class PathTest {
    static void write(String name, String text) throws IOException {
        FileOutputStream out = new FileOutputStream(name);
        out.write(text.getBytes());
        out.close();
    }

    static String read(String name) {
        try {
            BufferedReader in = new BufferedReader(new FileReader(name));
            String s = in.readLine();
            in.close();
            return s;
        } catch (IOException e) {
            return e.getClass().getName();
        }
    }

    static void show(String name) {
        File f = new File(name);
        System.out.println(name + ": " + f.exists() + " " + f.isDirectory() + " " + f.isFile() + " " + (f.isFile() ? f.length() + " " + read(name) : ""));
    }

    public static void main(String[] args) throws IOException {
        String base = args.length > 0 ? args[0] : "";
        String t = base + "pathtest";

        System.out.println(new File(t).mkdir() + " " + new File(t + "/./sub").mkdir());
        write(t + "/./one", "eins");
        write(t + "/sub/../two", "zwei");
        write("./" + t + "/sub/three", "drei");
        show(".");
        show("./");
        show("..");
        show("./" + t);
        show(t + "/.");
        show(t + "/one");
        show(t + "/./two");
        show("./" + t + "/sub/../sub/./three");
        show(t + "/sub/../..");
        show(t + "/sub/../../" + t + "/one");
        show(t + "/sub/..");
        show(t + "/sub/../nothing");
        show(new File(".").getAbsolutePath().length() > 0 ? "." : "");
        show(t + "/.one");

        File here = new File(".").getCanonicalFile();
        System.out.println(here.equals(new File(t + "/..").getCanonicalFile()));
        System.out.println(new File(here, t + "/one").equals(new File("./" + t + "/sub/.././one").getCanonicalFile()));
        String[] names = new File(t + "/sub/..").list();
        java.util.Arrays.sort(names);
        System.out.println(java.util.Arrays.asList(names));
        System.out.println(new File("./" + t + "/two").renameTo(new File(t + "/sub/../sub/four")));
        show(t + "/sub/four");
        System.out.println(new File("./" + t + "/one").delete());
        System.out.println(new File(t + "/./sub/three").delete());
        System.out.println(new File(t + "/sub/four").delete());
        System.out.println(new File(t + "/./sub").delete());
        System.out.println(new File("./" + t).delete());
        show(t);
    }
}
