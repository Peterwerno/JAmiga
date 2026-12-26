/*
 * File:    ci/ExtraTest.java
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

import java.beans.BeanInfo;
import java.beans.Introspector;
import java.beans.PropertyChangeEvent;
import java.beans.PropertyChangeListener;
import java.beans.PropertyChangeSupport;
import java.beans.PropertyDescriptor;
import java.beans.PropertyVetoException;
import java.beans.VetoableChangeListener;
import java.beans.VetoableChangeSupport;
import java.beans.XMLDecoder;
import java.beans.XMLEncoder;
import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileOutputStream;
import java.io.RandomAccessFile;
import java.nio.ByteBuffer;
import java.nio.CharBuffer;
import java.nio.channels.FileLock;
import java.nio.charset.Charset;
import java.sql.Date;
import java.sql.DriverManager;
import java.sql.SQLException;
import java.sql.Time;
import java.sql.Timestamp;
import java.text.Collator;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Calendar;
import java.util.GregorianCalendar;
import java.util.HashMap;
import java.util.Locale;
import java.util.TimeZone;
import java.util.logging.Formatter;
import java.util.logging.Handler;
import java.util.logging.Level;
import java.util.logging.LogRecord;
import java.util.logging.Logger;
import java.util.logging.MemoryHandler;
import java.util.logging.StreamHandler;
import javax.xml.parsers.DocumentBuilder;
import javax.xml.parsers.DocumentBuilderFactory;

/**
 * The smaller packages in extra.zip: java.beans, java.sql, the handlers of
 * java.util.logging, java.text.Collator and java.nio.charset. The output
 * must be the same as with the JDK.
 */
public class ExtraTest {
    static void line(String s) {
        System.out.println(s);
    }

    // ----- java.beans -----

    public static class Bean {
        private int size = 3;
        private String name = "n";
        private boolean open;
        private Object[] list = { "a", new Integer(1) };
        private HashMap map = new HashMap();
        private Bean child;
        private final PropertyChangeSupport changes = new PropertyChangeSupport(this);

        public Bean() {
        }

        public int getSize() {
            return size;
        }

        public void setSize(int s) {
            int old = size;
            size = s;
            changes.firePropertyChange("size", old, s);
        }

        public String getName() {
            return name;
        }

        public void setName(String s) {
            String old = name;
            name = s;
            changes.firePropertyChange("name", old, s);
        }

        public boolean isOpen() {
            return open;
        }

        public void setOpen(boolean b) {
            open = b;
        }

        public Object[] getList() {
            return list;
        }

        public void setList(Object[] l) {
            list = l;
        }

        public HashMap getMap() {
            return map;
        }

        public void setMap(HashMap m) {
            map = m;
        }

        public Bean getChild() {
            return child;
        }

        public void setChild(Bean b) {
            child = b;
        }

        public int getReadOnly() {
            return 5;
        }

        public void addPropertyChangeListener(PropertyChangeListener l) {
            changes.addPropertyChangeListener(l);
        }

        public void removePropertyChangeListener(PropertyChangeListener l) {
            changes.removePropertyChangeListener(l);
        }
    }

    static void beans() throws Exception {
        BeanInfo info = Introspector.getBeanInfo(Bean.class, Object.class);
        PropertyDescriptor[] p = info.getPropertyDescriptors();
        for (int i = 0; i < p.length; i++)
            line(p[i].getName() + " " + p[i].getPropertyType().getName() + " " + (p[i].getReadMethod() == null ? "-" : p[i].getReadMethod().getName())
                 + " " + (p[i].getWriteMethod() == null ? "-" : p[i].getWriteMethod().getName()) + " " + p[i].isBound());
        line("events " + info.getEventSetDescriptors().length + ", " + Introspector.decapitalize("URLName") + ", " + Introspector.decapitalize("FooBar"));
        Bean b = new Bean();
        PropertyChangeListener l = new PropertyChangeListener() {
            public void propertyChange(PropertyChangeEvent e) {
                line("change " + e.getPropertyName() + " " + e.getOldValue() + " " + e.getNewValue().toString().length());
            }
        };
        b.addPropertyChangeListener(l);
        b.setSize(4);
        b.setSize(4);
        b.setName("x < y & \u00e4");
        b.removePropertyChangeListener(l);
        b.setSize(5);
        VetoableChangeSupport v = new VetoableChangeSupport(b);
        v.addVetoableChangeListener(new VetoableChangeListener() {
            public void vetoableChange(PropertyChangeEvent e) throws PropertyVetoException {
                if (!"no".equals(e.getOldValue())) line("asked " + e.getOldValue() + " " + e.getNewValue());
                if ("no".equals(e.getNewValue())) throw new PropertyVetoException("no!", e);
            }
        });
        v.fireVetoableChange("p", "a", "b");
        try {
            v.fireVetoableChange("p", "b", "no");
            line("accepted");
        } catch (PropertyVetoException e) {
            line("veto " + e.getMessage());
        }

        // Long-term storage
        b.setOpen(true);
        b.setList(new Object[] { "z", new Double(1.5), null, new int[] { 1, 2 } });
        b.getMap().put("k", new ArrayList(Arrays.asList(new Object[] { "l1", "l2" })));
        Bean c = new Bean();
        c.setName("child");
        b.setChild(c);
        ByteArrayOutputStream o = new ByteArrayOutputStream();
        XMLEncoder e = new XMLEncoder(o);
        e.writeObject(b);
        e.writeObject("second");
        e.close();
        XMLDecoder d = new XMLDecoder(new ByteArrayInputStream(o.toByteArray()));
        Bean r = (Bean) d.readObject();
        line("read " + r.getSize() + " " + r.getName().equals(b.getName()) + " " + r.isOpen() + " " + r.getList().length + " " + r.getList()[1] + " " + r.getList()[2]
             + " " + ((int[]) r.getList()[3])[1] + " " + r.getMap() + " " + r.getChild().getName() + " " + r.getChild().getSize());
        line("read " + d.readObject());
        // A file written by the JDK
        String s = "<?xml version='1.0' encoding='UTF-8'?>\n<java version='1.4.2' class='java.beans.XMLDecoder'>\n"
            + " <object class='java.util.ArrayList'>\n  <void method='add'><int>7</int></void>\n  <void method='add'><string>a &amp; b</string></void>\n"
            + "  <void method='add'><object class='java.util.HashMap'><void method='put'><string>k</string><double>2.5</double></void></object></void>\n"
            + "  <void method='add'><array class='java.lang.String' length='2'><void index='1'><string>x</string></void></array></void>\n </object>\n</java>\n";
        ArrayList list = (ArrayList) new XMLDecoder(new ByteArrayInputStream(s.getBytes("UTF-8"))).readObject();
        line("list " + list.get(0) + " " + list.get(1) + " " + list.get(2) + " " + ((String[]) list.get(3))[1]);
    }

    // ----- java.sql -----

    static void sql() throws Exception {
        Date d = Date.valueOf("2004-02-29");
        line(d + " " + Time.valueOf("13:04:05") + " " + Timestamp.valueOf("2004-02-29 13:04:05.0125"));
        Timestamp t = Timestamp.valueOf("1999-12-31 23:59:59.999999999"), u = new Timestamp(t.getTime());
        line(t.getNanos() + " " + u + " " + t.after(u) + " " + t.equals(u) + " " + (t.compareTo(u) > 0));
        try {
            Date.valueOf("x");
            line("accepted");
        } catch (IllegalArgumentException e) {
            line("IllegalArgumentException");
        }
        try {
            DriverManager.getConnection("jdbc:nothing:x");
            line("connected");
        } catch (SQLException e) {
            line(e.getMessage() + " " + e.getSQLState() + " " + e.getErrorCode());
        }
    }

    // ----- java.util.Calendar and files -----

    static void date(Calendar c) {
        line(c.get(Calendar.YEAR) + "-" + c.get(Calendar.MONTH) + "-" + c.get(Calendar.DAY_OF_MONTH) + " " + c.get(Calendar.HOUR) + "h " + c.get(Calendar.HOUR_OF_DAY)
             + ":" + c.get(Calendar.MINUTE) + " week " + c.get(Calendar.WEEK_OF_YEAR) + " " + c.get(Calendar.WEEK_OF_MONTH) + " day " + c.get(Calendar.DAY_OF_YEAR)
             + " " + c.get(Calendar.DAY_OF_WEEK) + " " + c.getTimeInMillis());
    }

    static void calendar() throws Exception {
        Calendar c = new GregorianCalendar(TimeZone.getTimeZone("GMT"), Locale.US);
        for (int i = 0; i < 14; i++) {
            if (i == 7) {
                c.setFirstDayOfWeek(Calendar.MONDAY);
                c.setMinimalDaysInFirstWeek(4);
            }
            c.setTimeInMillis(1078056000000L);
            if (i == 1) c.set(Calendar.HOUR_OF_DAY, 0);
            if (i == 2) c.set(Calendar.DAY_OF_YEAR, 200);
            if (i == 3) c.set(2004, 13, 35);
            if (i == 4) c.add(Calendar.YEAR, 1);
            if (i == 5) c.add(Calendar.MONTH, 12);
            if (i == 6) c.clear(Calendar.HOUR);
            if (i == 7) c.set(2004, Calendar.DECEMBER, 31);
            if (i == 8) c.set(2005, Calendar.JANUARY, 2);
            if (i == 9) c.set(Calendar.WEEK_OF_YEAR, 53);
            if (i == 10) c.set(Calendar.YEAR, 2005);
            if (i == 11) c.set(Calendar.DAY_OF_WEEK, Calendar.WEDNESDAY);
            if (i == 12) c.roll(Calendar.DAY_OF_MONTH, 3);
            if (i == 13) {
                c.clear();
                c.set(2008, Calendar.DECEMBER, 29, 12, 30);
            }
            date(c);
        }
        File f = new File("extratest.lck");
        RandomAccessFile r = new RandomAccessFile(f, "rw");
        FileLock l = r.getChannel().tryLock();
        boolean valid = l.isValid();
        l.release();
        line("lock " + valid + " " + l.isValid());
        r.close();
        line("deleted " + f.delete());
        // A space in the name of an XML file, as it is and as %20
        f = new File("extra test.xml");
        FileOutputStream o = new FileOutputStream(f);
        o.write("<found/>".getBytes());
        o.close();
        DocumentBuilder b = DocumentBuilderFactory.newInstance().newDocumentBuilder();
        line(b.parse(f).getDocumentElement().getTagName() + " " + b.parse("file:extra%20test.xml").getDocumentElement().getTagName());
        f.delete();
    }

    // ----- java.util.logging -----

    static void logging() throws Exception {
        Logger log = Logger.getLogger("test.log");
        log.setUseParentHandlers(false);
        ByteArrayOutputStream o = new ByteArrayOutputStream();
        Formatter f = new Formatter() {
            public String format(LogRecord r) {
                return r.getLevel() + " " + r.getLoggerName() + ": " + formatMessage(r) + (r.getThrown() == null ? "" : " " + r.getThrown()) + "\n";
            }
        };
        Handler h = new StreamHandler(o, f);
        h.setLevel(Level.ALL);
        log.addHandler(h);
        log.setLevel(Level.FINE);
        log.info("one");
        log.fine("two");
        log.finer("three");
        log.log(Level.WARNING, "four {0} {1}", new Object[] { "x", new Integer(5) });
        log.log(Level.SEVERE, "five", new RuntimeException("oops"));
        Logger.getLogger("test.log.child").config("six");
        h.flush();
        System.out.print(o.toString());
        o.reset();
        log.removeHandler(h);
        MemoryHandler m = new MemoryHandler(h, 2, Level.SEVERE);
        log.addHandler(m);
        log.info("a");
        log.info("b");
        log.info("c");
        log.severe("d");
        h.flush();
        System.out.print(o.toString());
        line(Level.parse("WARNING").intValue() + " " + log.isLoggable(Level.FINE) + " " + Logger.getLogger("test.log.child").getParent().getName());
    }

    // ----- java.text.Collator -----

    static void collator() {
        String[] words = { "Zebra", "apfel", "\u00c4pfel", "Apfel", "banane", "Birne", "\u00e4hnlich", "Ahorn", "zu", "Zug", "\u00d6l", "oben", "stra\u00dfe", "strasse" };
        Collator c = Collator.getInstance(Locale.GERMANY);
        Arrays.sort(words, c);
        StringBuffer b = new StringBuffer();
        for (int i = 0; i < words.length; i++) {
            if (words[i].startsWith("str")) continue;
            for (int j = 0; j < words[i].length(); j++) {
                char x = words[i].charAt(j);
                b.append(x > '~' ? "\\u" + Integer.toHexString(x) : "" + x);
            }
            b.append(" ");
        }
        line(b.toString());
        c.setStrength(Collator.PRIMARY);
        line(c.compare("abc", "ABC") + " " + c.compare("a", "\u00e4") + " " + c.equals("Tag", "tag"));
        c.setStrength(Collator.SECONDARY);
        line(c.compare("abc", "ABC") + " " + (c.compare("a", "\u00e4") < 0));
        c.setStrength(Collator.TERTIARY);
        line((c.compare("abc", "ABC") < 0) + " " + (c.compare("b", "A") > 0) + " " + c.getCollationKey("a").compareTo(c.getCollationKey("a")));
    }

    // ----- java.nio.charset -----

    static void charset() throws Exception {
        String s = "A\u00e4\u20ac";
        String[] names = { "US-ASCII", "ISO-8859-1", "UTF-8", "UTF-16BE", "UTF-16LE", "UTF-16", "windows-1252", "ISO-8859-15", "ISO-8859-2" };
        for (int i = 0; i < names.length; i++) {
            Charset c = Charset.forName(names[i]);
            ByteBuffer b = c.encode(s);
            StringBuffer t = new StringBuffer(c.name() + " " + c.newEncoder().canEncode('\u20ac'));
            while (b.hasRemaining()) t.append(" ").append(Integer.toHexString(b.get() & 255));
            CharBuffer d = c.decode(ByteBuffer.wrap(new byte[] { 65, 66, 67, 68 }));
            line(t + " " + d.length());
        }
        line(Charset.isSupported("latin1") + " " + Charset.forName("cp1252").name() + " " + Charset.forName("koi8-r").newEncoder().canEncode("\u0416\u00e4") + " " + Charset.isSupported("x-nothing"));
    }

    public static void main(String[] args) throws Exception {
        String what = args.length > 0 ? args[0] : "beans sql calendar logging collator charset";
        if (what.indexOf("beans") >= 0) beans();
        if (what.indexOf("sql") >= 0) sql();
        if (what.indexOf("calendar") >= 0) calendar();
        if (what.indexOf("logging") >= 0) logging();
        if (what.indexOf("collator") >= 0) collator();
        if (what.indexOf("charset") >= 0) charset();
        line("DONE");
    }
}
