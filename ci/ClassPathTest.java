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

import java.io.File;
import java.net.URL;
import java.net.URLClassLoader;

/**
 * Class-Path in the manifests of JARs (see ci/classpath-test.sh), in the
 * class path of the VM and in an URLClassLoader. As with the JDK.
 */
public class ClassPathTest {

    static void find(ClassLoader l, String name) {
        try {
            Class c = Class.forName(name, true, l);
            System.out.println(name + ": " + c.newInstance());
        } catch (ClassNotFoundException e) {
            System.out.println(name + ": not found");
        } catch (Exception e) {
            System.out.println(name + ": " + e);
        }
    }

    static String text(URL u) throws Exception {
        if (u == null) return "null";
        byte[] b = new byte[100];
        java.io.InputStream in = u.openStream();
        int n = in.read(b);
        in.close();
        return new String(b, 0, n);
    }

    public static void main(String[] args) throws Exception {
        String[] names = { "One", "Two", "three.Three", "Four", "Five", "Missing" };
        ClassLoader own = ClassPathTest.class.getClassLoader();
        if (args.length > 0) {
            URL[] urls = { new File(args[0]).toURL() };
            URLClassLoader l = new URLClassLoader(urls);
            own = l;
            System.out.println(l.getURLs().length);
        }
        for (int i = 0; i < names.length; i++) find(own, names[i]);
        System.out.println(text(own.getResource("data.txt")) + " " + text(own.getResource("dir.txt")));
    }
}
