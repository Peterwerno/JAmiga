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
package de.jamiga.print;

import java.awt.print.PageFormat;
import java.awt.print.Paper;
import java.io.File;
import java.io.FileInputStream;
import java.io.IOException;
import java.util.Locale;
import java.util.Vector;
import javax.print.attribute.standard.MediaSizeName;

/**
 * The printers of the Amiga as the program Prefs/Printer has saved them.
 * Reading that does not open the printer: some ask for a file name then.
 */
final class Printers {
    private static final String[] FILES = { "ENV:Sys/", "ENVARC:Sys/" };

    /** The sizes of paper of the preferences, in the order of their numbers */
    private static final MediaSizeName[] PAPER = {
        MediaSizeName.NA_LETTER, MediaSizeName.NA_LEGAL, MediaSizeName.NA_LETTER, null, null,
        MediaSizeName.ISO_A0, MediaSizeName.ISO_A1, MediaSizeName.ISO_A2, MediaSizeName.ISO_A3, MediaSizeName.ISO_A4,
        MediaSizeName.ISO_A5, MediaSizeName.ISO_A6, MediaSizeName.ISO_A7, MediaSizeName.ISO_A8
    };

    final int unit;
    final String name;
    final String driver;
    final MediaSizeName paper;
    /** The device of the port that it is connected to */
    String port = "parallel.device";
    int portUnit, portFlags;

    private Printers(int unit, String name, String driver, MediaSizeName paper) {
        this.unit = unit;
        this.name = name;
        this.driver = driver;
        this.paper = paper;
    }

    /**
     * Do we send PostScript? With -Dde.jamiga.print=bitmap the driver gets
     * dots and texts like any other
     */
    boolean isPostScript() {
        String s = System.getProperty("de.jamiga.print", "");
        return !s.equals("bitmap") && !s.equals("strips") && driver.toLowerCase(java.util.Locale.ENGLISH).indexOf("postscript") >= 0;
    }

    /** A4, or what is usual in North America */
    static MediaSizeName usualPaper() {
        String country = Locale.getDefault().getCountry();
        return country.equals("US") || country.equals("CA") ? MediaSizeName.NA_LETTER : MediaSizeName.ISO_A4;
    }

    private static byte[] read(String name) {
        for(int i = 0; i < FILES.length; i++) {
            File f = new File(FILES[i] + name);
            if(!f.isFile()) continue;
            try {
                FileInputStream in = new FileInputStream(f);
                try {
                    byte[] b = new byte[(int)Math.min(f.length(), 65536)];
                    int n = 0, k;
                    while(n < b.length && (k = in.read(b, n, b.length - n)) > 0) n += k;
                    return b;
                }
                finally {
                    in.close();
                }
            }
            catch(IOException e) {
            }
        }
        return null;
    }

    private static int number(byte[] b, int at, int bytes) {
        int n = 0;
        for(int i = 0; i < bytes; i++) n = n << 8 | (at + i < b.length ? b[at + i] & 255 : 0);
        return n;
    }

    private static String text(byte[] b, int at, int most) {
        StringBuffer s = new StringBuffer();
        for(int i = at; i < at + most && i < b.length && b[i] != 0; i++) s.append((char)(b[i] & 255));
        return s.toString();
    }

    /** An IFF file of the type PREF, with the parts PTXT and (since OS 3.5) PUNT and PDEV */
    private static Printers parse(int unit, byte[] b) {
        String driver = "", name = "", port = null, other = "";
        int portUnit = 0, portFlags = 0;
        MediaSizeName paper = null;
        if(b != null) for(int at = 12; at + 8 <= b.length; ) {
            String type = text(b, at, 4);
            int length = number(b, at + 4, 4);
            at += 8;
            if(length < 0 || length > b.length) break;
            if(type.equals("PTXT")) {
                driver = text(b, at + 16, 30);
                port = number(b, at + 46, 1) == 1 ? "serial.device" : null;
                int size = number(b, at + 50, 2);
                if(size < PAPER.length) paper = PAPER[size];
            }
            else if(type.equals("PUNT")) {
                other = text(b, at + 24, 32);
                portUnit = number(b, at + 16, 4);
                portFlags = number(b, at + 20, 4);
            }
            else if(type.equals("PDEV")) name = text(b, at + 20, 32);
            at += length + 1 & ~1;
        }
        if(driver.length() == 0) driver = "generic";
        if(name.length() == 0) name = unit == 0 ? driver : driver + " " + (unit + 1);
        Printers p = new Printers(unit, name, driver, paper == null ? usualPaper() : paper);
        if(other.length() > 0) {
            p.port = other.endsWith(".device") ? other : other + ".device";
            p.portUnit = portUnit;
            p.portFlags = portFlags;
        }
        else if(port != null) p.port = port;
        return p;
    }

    private static Printers[] list;
    private static long read;

    /** The first is the one that programs use when nothing else was chosen */
    static synchronized Printers[] list() {
        // (they can change while a program runs)
        long now = System.currentTimeMillis();
        if(list != null && now - read < 5000 && now >= read) return list;
        read = now;
        Vector v = new Vector();
        byte[] b = read("printer.prefs");
        if(b != null || new File("DEVS:printer.device").exists()) v.addElement(parse(0, b));
        for(int i = 1; i < 10; i++) {
            b = read("printer" + i + ".prefs");
            if(b != null) v.addElement(parse(i, b));
        }
        list = new Printers[v.size()];
        v.copyInto(list);
        return list;
    }

    /** The paper of a printer with margins of an inch, as Java does it */
    static PageFormat page(MediaSizeName size) {
        float[] s = Settings.points(size);
        Paper p = new Paper();
        p.setSize(s[0], s[1]);
        double margin = Math.min(72, Math.min(s[0], s[1]) / 6);
        p.setImageableArea(margin, margin, s[0] - 2 * margin, s[1] - 2 * margin);
        PageFormat f = new PageFormat();
        f.setPaper(p);
        return f;
    }
}
