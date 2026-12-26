/*
 * File:    ci/FieldTest.java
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

import java.lang.reflect.Field;
import java.lang.reflect.Method;
import java.util.HashMap;

/**
 * Fields, read and written through java.lang.reflect.Field: all types,
 * static and not, with every getXxx() and setXxx(), and the exceptions.
 * The output must be the same as with the JDK.
 */
public class FieldTest {
    public boolean z = true;
    public byte b = -5;
    public char c = '\u00e4';
    public short s = -1234;
    public int i = 0x4800008b;
    public long j = -123456789012345L;
    public float f = 1.5f;
    public double d = -2.25;
    public String str = "Text";
    public int[] arr = { 1, 2, 3 };
    public Number num = new Integer(7);

    public static boolean sz = true;
    public static byte sb = -6;
    public static char sc = 'x';
    public static short ss = -4321;
    public static int si = 123456789;
    public static long sj = 9876543210L;
    public static float sf = -0.5f;
    public static double sd = 1024.125;
    public static String sstr = "statisch";
    public static int[] sarr = { 4 };
    public static Number snum = new Long(8);

    public static final int CONST = 0x48000001;
    public final int fin = Integer.parseInt("42");

    static final String[] NAMES = {
        "z", "b", "c", "s", "i", "j", "f", "d", "str", "arr", "num",
        "sz", "sb", "sc", "ss", "si", "sj", "sf", "sd", "sstr", "sarr", "snum"
    };
    static final Object[] VALUES = {
        Boolean.FALSE, new Byte((byte) -100), new Character('\u00ff'), new Short((short) -200),
        new Integer(-70000), new Long(1L << 40), new Float(3.25f), new Double(1e10),
        "neu", new int[] { 9, 8 }, null
    };

    static String show(Object o) {
        if (o == null) return "null";
        if (o instanceof int[]) return "int[" + ((int[]) o).length + "]";
        if (o instanceof Character) return "Character " + (int) ((Character) o).charValue();
        // (toString() of the JDK 8 shows more digits than needed)
        if (o instanceof Float) return "Float " + Integer.toHexString(((Float) o).intValue()) + " " + Float.floatToIntBits(((Float) o).floatValue());
        return o.getClass().getName() + " " + o;
    }

    static String name(Throwable t) { return t.getClass().getName(); }

    static String get(Field f, Object o, int type) {
        try {
            switch (type) {
                case 0: return "" + f.getBoolean(o);
                case 1: return "" + f.getByte(o);
                case 2: return "" + (int) f.getChar(o);
                case 3: return "" + f.getShort(o);
                case 4: return "" + f.getInt(o);
                case 5: return "" + f.getLong(o);
                case 6: return "" + Float.floatToIntBits(f.getFloat(o));
                case 7: return "" + Double.doubleToLongBits(f.getDouble(o));
                default: return show(f.get(o));
            }
        } catch (IllegalArgumentException e) {
            return "-";
        } catch (Exception e) {
            return name(e);
        }
    }

    static String set(Field f, Object o, int type) {
        try {
            switch (type) {
                case 0: f.setBoolean(o, false); break;
                case 1: f.setByte(o, (byte) -7); break;
                case 2: f.setChar(o, '\u00f6'); break;
                case 3: f.setShort(o, (short) -300); break;
                case 4: f.setInt(o, 16777217); break;
                case 5: f.setLong(o, -(1L << 50) - 3); break;
                case 6: f.setFloat(o, 0.1f); break;
                case 7: f.setDouble(o, 1.0 / 3); break;
            }
        } catch (IllegalArgumentException e) {
            return "-";
        } catch (Exception e) {
            return name(e);
        }
        // the program itself must see the new value, too
        return show(((FieldTest) o).direct(f.getName()));
    }

    static String setObject(Field f, Object o, Object value) {
        try {
            f.set(o, value);
        } catch (IllegalArgumentException e) {
            return "-";
        } catch (Exception e) {
            return name(e);
        }
        return show(((FieldTest) o).direct(f.getName()));
    }

    Object direct(String n) {
        if (n.equals("z")) return new Boolean(z);
        if (n.equals("b")) return new Byte(b);
        if (n.equals("c")) return new Character(c);
        if (n.equals("s")) return new Short(s);
        if (n.equals("i")) return new Integer(i);
        if (n.equals("j")) return new Long(j);
        if (n.equals("f")) return new Float(f);
        if (n.equals("d")) return new Double(d);
        if (n.equals("str")) return str;
        if (n.equals("arr")) return arr;
        if (n.equals("num")) return num;
        if (n.equals("sz")) return new Boolean(sz);
        if (n.equals("sb")) return new Byte(sb);
        if (n.equals("sc")) return new Character(sc);
        if (n.equals("ss")) return new Short(ss);
        if (n.equals("si")) return new Integer(si);
        if (n.equals("sj")) return new Long(sj);
        if (n.equals("sf")) return new Float(sf);
        if (n.equals("sd")) return new Double(sd);
        if (n.equals("sstr")) return sstr;
        if (n.equals("sarr")) return sarr;
        if (n.equals("snum")) return snum;
        return "?";
    }

    public static String wide(long a, double b, int c) { return a + " " + b + " " + c; }

    public static void main(String[] args) throws Exception {
        FieldTest t = new FieldTest();
        Class cl = FieldTest.class;

        for (int n = 0; n < NAMES.length; n++) {
            Field f = cl.getField(NAMES[n]);
            StringBuffer line = new StringBuffer(NAMES[n]);
            line.append(" (").append(f.getType().getName()).append("): ");
            line.append(get(f, t, 8));
            for (int k = 0; k < 8; k++) line.append(" | ").append(get(f, t, k));
            System.out.println(line);
        }
        for (int n = 0; n < NAMES.length; n++) {
            Field f = cl.getField(NAMES[n]);
            StringBuffer line = new StringBuffer("set ").append(NAMES[n]).append(":");
            for (int k = 0; k < 8; k++) line.append(" | ").append(set(f, t, k));
            System.out.println(line);
            line = new StringBuffer("set(Object) ").append(NAMES[n]).append(":");
            for (int k = 0; k < VALUES.length; k++) {
                line.append(" | ").append(setObject(f, t, VALUES[k]));
            }
            System.out.println(line);
        }

        // what the Eclipse compiler does with its messages
        Field f = cl.getField("CONST");
        HashMap table = new HashMap();
        table.put(f.get(null), f.getName());
        System.out.println("table: " + table.get(new Integer(CONST)));

        try { cl.getField("i").get(null); } catch (Exception e) { System.out.println("no object: " + name(e)); }
        try { cl.getField("i").setInt(null, 1); } catch (Exception e) { System.out.println("no object: " + name(e)); }
        try { cl.getField("i").set(t, null); } catch (Exception e) { System.out.println("null as int: " + name(e)); }
        try { cl.getField("i").get("String"); } catch (Exception e) { System.out.println("other class: " + name(e)); }
        try { cl.getField("str").set("String", "x"); } catch (Exception e) { System.out.println("other class: " + name(e)); }
        try { f.setInt(null, 1); } catch (Exception e) { System.out.println("static final: " + name(e)); }
        f = cl.getField("fin");
        try { f.set(t, new Integer(1)); } catch (Exception e) { System.out.println("final: " + name(e)); }
        f.setAccessible(true);
        f.setInt(t, 43);
        System.out.println("final, accessible: " + f.get(t));

        // arguments of a call become larger types, too
        Method m = cl.getMethod("wide", new Class[] { long.class, double.class, int.class });
        System.out.println(m.invoke(null, new Object[] { new Integer(-3), new Float(0.5f), new Character('A') }));
        System.out.println(m.invoke(null, new Object[] { new Byte((byte) -3), new Long(4), new Short((short) -1) }));
        try {
            m.invoke(null, new Object[] { new Integer(1), new Integer(2), new Long(3) });
        } catch (IllegalArgumentException e) {
            System.out.println("long as int: " + name(e));
        }

        // an interface has no superclass, and not the methods of Object
        System.out.println("interface: " + Runnable.class.getSuperclass() + ", methods: " + Runnable.class.getMethods().length);

        // many objects: the garbage collection must not hurt
        f = cl.getField("i");
        int sum = 0;
        for (int n = 0; n < 5000; n++) {
            f.set(t, new Integer(n));
            sum += ((Integer) f.get(t)).intValue();
        }
        System.out.println("sum: " + sum);
    }
}
