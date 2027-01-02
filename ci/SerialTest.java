/*
 * File:    ci/SerialTest.java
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

import java.awt.Color;
import java.awt.Point;
import java.io.*;
import java.util.*;

/**
 * Serialization: writes objects, reads them again and prints what came back.
 * Must print the same as with the JDK, also the computed serialVersionUIDs.
 * "SerialTest font" needs a screen (java.awt.Font), "SerialTest time" shows
 * how long the steps take.
 */
public class SerialTest {
    /** Not Serializable and abstract: its constructor runs when a subclass is read */
    abstract static class Base {
        protected Vector listeners = new Vector();
        protected int base = 7;

        abstract int value();
    }

    static class Model extends Base implements Serializable, Comparable {
        private int[][] numbers = {{1, 2}, {3}};
        private Object[][] cells = {{"a", null}, {new Integer(5), "a"}};
        private boolean[][] lock = new boolean[2][1];
        private transient String lost = "lost";
        protected static int count = 3;
        long big = 1L << 40;
        double real = 0.75;

        public Model() {
            base = 8;
        }

        int value() {
            return numbers[0][1] + numbers[1][0];
        }

        public int compareTo(Object o) {
            return 0;
        }

        private void hidden() {
        }

        protected String[] names(int a, long[] b, String c) throws IOException {
            return null;
        }
    }

    /** Writes something of its own after the fields */
    static class Own implements Serializable {
        int size = 3;
        transient int[] sizes = {10, 20, 30};

        private void writeObject(ObjectOutputStream out) throws IOException {
            out.defaultWriteObject();
            for (int i = 0; i < size; i++) out.writeInt(sizes[i]);
        }

        private void readObject(ObjectInputStream in) throws IOException, ClassNotFoundException {
            in.defaultReadObject();
            sizes = new int[size];
            for (int i = 0; i < size; i++) sizes[i] = in.readInt();
        }
    }

    static class Child extends Own {
        Object self = this;
        Class type = String[].class;
    }

    /** Its class initializer is not the one of Model */
    static class Sub extends Model {
        private final String text = new String("final");
        private final int number = "abc".length();
    }

    interface Marker extends Serializable {
    }

    static class Bad implements Serializable {
        Object thread = new Object();
    }

    static byte[] write(Object o) throws IOException {
        ByteArrayOutputStream bytes = new ByteArrayOutputStream();
        ObjectOutputStream out = new ObjectOutputStream(bytes);
        out.writeInt(42);
        out.writeObject(o);
        out.writeUTF("end");
        out.close();
        return bytes.toByteArray();
    }

    static Object read(byte[] data) throws Exception {
        ObjectInputStream in = new ObjectInputStream(new ByteArrayInputStream(data));
        if (in.readInt() != 42) throw new IOException("start");
        Object o = in.readObject();
        if (!in.readUTF().equals("end")) throw new IOException("end");
        return o;
    }

    static void uid(Class c) {
        System.out.println(c.getName() + " " + ObjectStreamClass.lookup(c).getSerialVersionUID());
    }

    static void font() throws Exception {
        java.awt.Font f = (java.awt.Font) read(write(new java.awt.Font("Serif", java.awt.Font.BOLD, 14)));
        System.out.println("font " + f.getName() + " " + f.getStyle() + " " + f.getSize());
    }

    static void time() throws Exception {
        Object[] all = {new Model(), new Own(), new Child(), new Hashtable(), new Date(0), new Vector(), new Model[1]};
        for (int i = 0; i < all.length; i++) {
            long a = System.currentTimeMillis();
            byte[] data = write(all[i]);
            long b = System.currentTimeMillis();
            read(data);
            long c = System.currentTimeMillis();
            read(write(all[i]));
            System.out.println(all[i].getClass().getName() + ": write " + (b - a) + " read " + (c - b)
                + " again " + (System.currentTimeMillis() - c) + " ms");
        }
    }

    public static void main(String[] args) throws Exception {
        if (args.length > 0 && args[0].equals("font")) {
            font();
            System.exit(0);  // the toolkit runs on
        }
        if (args.length > 0 && args[0].equals("time")) {
            time();
            return;
        }
        uid(Model.class);
        uid(Own.class);
        uid(Child.class);
        uid(Sub.class);
        uid(Bad.class);
        uid(Point.class);
        uid(Marker.class);

        Model m = new Model();
        m.listeners.add("not written");
        m.base = 9;
        m.lock[1][0] = true;
        m = (Model) read(write(m));
        System.out.println("model " + m.base + " " + m.listeners + " " + m.value() + " " + m.lost + " " + m.cells[1][0]
            + " " + (m.cells[0][0] == m.cells[1][1]) + " " + m.cells[0][1] + " " + m.lock[0][0] + m.lock[1][0]
            + " " + m.big + " " + m.real);

        Child c = (Child) read(write(new Child()));
        System.out.println("child " + c.sizes[2] + " " + (c.self == c) + " " + c.type.getName());

        Sub s = (Sub) read(write(new Sub()));
        System.out.println("sub " + s.text + " " + s.number + " " + s.value());
        Model[] models = (Model[]) read(write(new Model[] {m, null, m}));
        System.out.println("array " + models.length + " " + (models[0] == models[2]) + " " + models[1]);

        HashMap map = new HashMap();
        map.put(new Point(1, 2), Color.yellow);
        map.put("list", new ArrayList(Arrays.asList(new String[] {"x", "y"})));
        map.put("set", new HashSet(Collections.singleton(new Long(-5))));
        map.put("text", "\u00e4\u20ac");
        map = (HashMap) read(write(map));
        System.out.println("map " + map.size() + " " + map.get(new Point(1, 2)) + " " + map.get("list") + " "
            + map.get("set") + " " + map.get("text").equals("\u00e4\u20ac"));
        System.out.println("bytes " + write(new Model()).length + " " + write(new Child()).length);
        System.out.println("locale " + read(write(new Locale("de", "AT", "POSIX"))));
        try {
            write(new Bad());
        } catch (NotSerializableException e) {
            System.out.println("bad " + e.getMessage());
        }
        System.out.println("END");
    }
}
