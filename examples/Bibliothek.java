/*
 * Bibliothek.java - tries a cross section of the class library. Each
 * check runs on its own, so a missing class (NoClassDefFoundError) or a
 * failure only marks that line.
 *
 * Java 1.4 source level.
 * Run: java Bibliothek
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

import java.io.*;
import java.math.BigInteger;
import java.text.*;
import java.util.*;
import java.util.regex.*;
import java.util.zip.CRC32;

public class Bibliothek {
    static int ok, failed;

    interface Check { String run() throws Exception; }

    static void check(String name, String expected, Check c) {
        String got;
        try {
            got = c.run();
        }
        catch (Throwable t) {
            got = t.toString();
        }
        boolean good = expected.equals(got);
        if (good) ok++; else failed++;
        System.out.println((good ? "ok     " : "FEHLER ") + name
            + (good ? "" : "  (erwartet \"" + expected + "\", bekommen \"" + got + "\")"));
    }

    public static void main(String[] args) {
        long start = System.currentTimeMillis();
        System.out.println("JAmiga Klassenbibliothek-Test");

        check("BigInteger 30!", "265252859812191058636308480000000", new Check() {
            public String run() {
                BigInteger f = BigInteger.ONE;
                for (int i = 2; i <= 30; i++) f = f.multiply(BigInteger.valueOf(i));
                return f.toString();
            }
        });
        check("BigInteger modPow", "445", new Check() {
            public String run() {
                return new BigInteger("4").modPow(new BigInteger("13"), new BigInteger("497")).toString();
            }
        });
        check("Arrays.sort int[]", "[1, 2, 3, 5, 8, 9]", new Check() {
            public String run() {
                int[] a = { 5, 3, 9, 1, 8, 2 };
                Arrays.sort(a);
                StringBuffer sb = new StringBuffer("[");
                for (int i = 0; i < a.length; i++) sb.append(i > 0 ? ", " : "").append(a[i]);
                return sb.append("]").toString();
            }
        });
        check("Collections.sort + ArrayList", "[Amiga, Atari, C64, Java]", new Check() {
            public String run() {
                List l = new ArrayList(Arrays.asList(new String[] { "Java", "C64", "Amiga", "Atari" }));
                Collections.sort(l);
                return l.toString();
            }
        });
        check("HashMap/TreeMap", "{a=1, b=2, c=3}", new Check() {
            public String run() {
                Map m = new HashMap();
                m.put("c", new Integer(3)); m.put("a", new Integer(1)); m.put("b", new Integer(2));
                return new TreeMap(m).toString();
            }
        });
        check("LinkedList/Stack", "3 2 1", new Check() {
            public String run() {
                Stack s = new Stack();
                LinkedList l = new LinkedList();
                for (int i = 1; i <= 3; i++) s.push(new Integer(i));
                while (!s.isEmpty()) l.add(s.pop());
                return l.get(0) + " " + l.get(1) + " " + l.get(2);
            }
        });
        check("Hashtable/Enumeration", "6", new Check() {
            public String run() {
                Hashtable h = new Hashtable();
                for (int i = 1; i <= 3; i++) h.put("k" + i, new Integer(i));
                int sum = 0;
                for (Enumeration e = h.elements(); e.hasMoreElements();) sum += ((Integer) e.nextElement()).intValue();
                return String.valueOf(sum);
            }
        });
        check("StringTokenizer", "4", new Check() {
            public String run() {
                return String.valueOf(new StringTokenizer("eins zwei,drei vier", " ,").countTokens());
            }
        });
        check("Random mit Startwert", "-1170105035 234785527", new Check() {
            public String run() {
                Random r = new Random(42);
                return r.nextInt() + " " + r.nextInt();
            }
        });
        check("Properties", "Amiga 500", new Check() {
            public String run() throws Exception {
                Properties p = new Properties();
                p.load(new ByteArrayInputStream("rechner=Amiga 500\n# Kommentar\n".getBytes()));
                return p.getProperty("rechner");
            }
        });
        check("BitSet", "{1, 3, 5}", new Check() {
            public String run() {
                BitSet b = new BitSet();
                b.set(1); b.set(3); b.set(5);
                return b.toString();
            }
        });
        check("Calendar", "1985-07-23", new Check() {
            public String run() {
                Calendar c = new GregorianCalendar(1985, Calendar.JULY, 23);
                int m = c.get(Calendar.MONTH) + 1, d = c.get(Calendar.DAY_OF_MONTH);
                return c.get(Calendar.YEAR) + "-" + (m < 10 ? "0" : "") + m + "-" + d;
            }
        });
        check("SimpleDateFormat", "23.07.1985", new Check() {
            public String run() {
                SimpleDateFormat f = new SimpleDateFormat("dd.MM.yyyy");
                return f.format(new GregorianCalendar(1985, Calendar.JULY, 23).getTime());
            }
        });
        check("DecimalFormat", "1,234.57", new Check() {
            public String run() {
                return new DecimalFormat("#,##0.00", new DecimalFormatSymbols(Locale.US)).format(1234.5678);
            }
        });
        check("MessageFormat", "Amiga hat 4096 Farben", new Check() {
            public String run() {
                return MessageFormat.format("{0} hat {1} Farben", new Object[] { "Amiga", "4096" });
            }
        });
        check("Regex", "2 Treffer: 1985, 1992", new Check() {
            public String run() {
                Matcher m = Pattern.compile("[0-9]{4}").matcher("A1000 (1985) und A1200 (1992)x");
                String r = "";
                int n = 0;
                while (m.find()) {
                    String g = m.group();
                    if (g.startsWith("19")) { r += (n++ > 0 ? ", " : "") + g; }
                }
                return n + " Treffer: " + r;
            }
        });
        check("String.split", "3", new Check() {
            public String run() {
                return String.valueOf("a:b:c".split(":").length);
            }
        });
        check("CRC32", "cbf43926", new Check() {
            public String run() {
                CRC32 c = new CRC32();
                c.update("123456789".getBytes());
                return Long.toHexString(c.getValue());
            }
        });
        check("Datei schreiben/lesen", "Zeile 2", new Check() {
            public String run() throws Exception {
                File f = new File("T:jamiga-test.txt");
                if (!new File("T:").exists()) f = new File("jamiga-test.txt");
                PrintWriter w = new PrintWriter(new FileWriter(f));
                w.println("Zeile 1");
                w.println("Zeile 2");
                w.close();
                BufferedReader r = new BufferedReader(new FileReader(f));
                r.readLine();
                String s = r.readLine();
                r.close();
                f.delete();
                return s;
            }
        });
        check("DataOutput/DataInput", "42 3.5 Amiga", new Check() {
            public String run() throws Exception {
                ByteArrayOutputStream bo = new ByteArrayOutputStream();
                DataOutputStream o = new DataOutputStream(bo);
                o.writeInt(42); o.writeDouble(3.5); o.writeUTF("Amiga");
                DataInputStream i = new DataInputStream(new ByteArrayInputStream(bo.toByteArray()));
                return i.readInt() + " " + i.readDouble() + " " + i.readUTF();
            }
        });
        check("Serialisierung", "[x, y]", new Check() {
            public String run() throws Exception {
                ByteArrayOutputStream bo = new ByteArrayOutputStream();
                ObjectOutputStream o = new ObjectOutputStream(bo);
                ArrayList l = new ArrayList();
                l.add("x"); l.add("y");
                o.writeObject(l);
                o.close();
                return new ObjectInputStream(new ByteArrayInputStream(bo.toByteArray())).readObject().toString();
            }
        });
        check("Reflection", "length", new Check() {
            public String run() throws Exception {
                return String.class.getMethod("length", new Class[0]).getName();
            }
        });
        check("Class.forName", "java.util.Vector", new Check() {
            public String run() throws Exception {
                return Class.forName("java.util.Vector").newInstance().getClass().getName();
            }
        });
        check("System.getProperty", "true", new Check() {
            public String run() {
                return String.valueOf(System.getProperty("java.version") != null && System.getProperty("line.separator") != null);
            }
        });

        System.out.println();
        System.out.println("Ergebnis: " + ok + " ok, " + failed + " Fehler, "
            + (System.currentTimeMillis() - start) + " ms");
    }
}
