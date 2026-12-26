/*
 * File:    ci/PrefsTest.java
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

import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.util.Arrays;
import java.util.prefs.BackingStoreException;
import java.util.prefs.InvalidPreferencesFormatException;
import java.util.prefs.NodeChangeEvent;
import java.util.prefs.NodeChangeListener;
import java.util.prefs.PreferenceChangeEvent;
import java.util.prefs.PreferenceChangeListener;
import java.util.prefs.Preferences;

/**
 * java.util.prefs. The output must be the same as with the JDK.
 *   java PrefsTest          everything (removes its node at the end)
 *   java PrefsTest put      leaves an entry without flush()
 *   java PrefsTest get      shows it, and removes it
 *   java PrefsTest events   the listeners (needs threads)
 */
public class PrefsTest {
    static void line(String s) {
        System.out.println(s);
    }

    static String list(String[] s) {
        Arrays.sort(s);
        return Arrays.asList(s).toString();
    }

    static void show(Preferences p) throws BackingStoreException {
        String[] keys = p.keys();
        Arrays.sort(keys);
        StringBuffer b = new StringBuffer(p.absolutePath() + " " + list(p.childrenNames()));
        for (int i = 0; i < keys.length; i++) b.append(" ").append(keys[i]).append("=").append(p.get(keys[i], "?"));
        line(b.toString());
        String[] names = p.childrenNames();
        Arrays.sort(names);
        for (int i = 0; i < names.length; i++) show(p.node(names[i]));
    }

    static void all() throws Exception {
        Preferences root = Preferences.userRoot();
        line(root.name() + "|" + root.absolutePath() + "|" + root.isUserNode() + "|" + (root.parent() == null) + "|" + Preferences.systemRoot().isUserNode());
        Preferences p = root.node("jamiga test/one");
        line(p.name() + " " + p.absolutePath() + " " + p.parent().name() + " " + p);
        p.put("text", "Hallo <W\u00e4lt> & \"so\"\n=:#!\\ \u20ac");
        p.putInt("int", -42);
        p.putLong("long", 1234567890123L);
        p.putBoolean("yes", true);
        p.putDouble("double", 2.5);
        p.putFloat("float", 1.5f);
        p.putByteArray("bytes", new byte[] { 0, 1, -1, 127, -128 });
        p.put("a key: with = all # sorts/of\\things", "x");
        p.put("empty", "");
        p.node("two/three").put("deep", "1");
        p.flush();
        line(p.getInt("int", 0) + " " + p.getLong("long", 0) + " " + p.getBoolean("yes", false) + " " + p.getDouble("double", 0) + " " + p.getFloat("float", 0));
        byte[] b = p.getByteArray("bytes", null);
        line(b.length + " " + b[2] + " " + b[4] + " " + p.getInt("text", 7) + " " + p.get("none", "default") + " " + p.getInt("none", 8));
        line(list(p.keys()).length() + " keys, text has " + p.get("text", "").length() + " " + (int) p.get("text", "").charAt(p.get("text", "").length() - 1));
        line("exists " + root.nodeExists("jamiga test") + " " + root.nodeExists("jamiga test/four") + " " + p.nodeExists("two/three") + " " + p.nodeExists("/jamiga test/one"));
        show(p.node("two"));

        // Export and import
        ByteArrayOutputStream out = new ByteArrayOutputStream();
        p.exportSubtree(out);
        ByteArrayOutputStream single = new ByteArrayOutputStream();
        p.node("two").exportNode(single);
        String s = single.toString("UTF-8");
        line("export " + (s.indexOf("<node name=\"two\">") > 0) + " " + (s.indexOf("three") < 0) + " " + (s.indexOf("<root type=\"user\">") > 0));
        p.clear();
        p.node("two").removeNode();
        line("after clear " + p.keys().length + " " + list(p.childrenNames()));
        Preferences.importPreferences(new ByteArrayInputStream(out.toByteArray()));
        line("after import " + p.keys().length + " " + p.get("text", "").length() + " " + p.getInt("int", 0) + " " + p.get("a key: with = all # sorts/of\\things", null)
             + " " + p.node("two/three").get("deep", null));
        try {
            Preferences.importPreferences(new ByteArrayInputStream("<x/>".getBytes()));
            line("imported");
        } catch (InvalidPreferencesFormatException e) {
            line("InvalidPreferencesFormatException");
        }

        // What is not allowed
        for (int i = 0; i < 7; i++)
            try {
                if (i == 0) p.node("a//b");
                if (i == 1) p.node("a/");
                if (i == 2) p.put(null, "x");
                if (i == 3) p.put("x", null);
                if (i == 4) root.removeNode();
                if (i == 5) p.put(new String(new char[Preferences.MAX_KEY_LENGTH + 1]).replace('\0', 'k'), "x");
                if (i == 6) p.put("k", new String(new char[Preferences.MAX_VALUE_LENGTH + 1]).replace('\0', 'v'));
                line(i + " accepted");
            } catch (Exception e) {
                line(i + " " + e.getClass().getName());
            }
        Preferences two = p.node("two");
        two.removeNode();
        try {
            two.get("a", "b");
            line("not removed");
        } catch (IllegalStateException e) {
            line("removed");
        }
        line("exists " + p.nodeExists("two") + " " + two.nodeExists(""));
        line(Preferences.userNodeForPackage(String.class).absolutePath());
        Preferences all = root.node("jamiga test");
        all.removeNode();
        root.flush();
        line("exists " + all.nodeExists(""));
    }

    static void events() throws Exception {
        final StringBuffer log = new StringBuffer();
        Preferences p = Preferences.userRoot().node("jamiga events");
        p.addPreferenceChangeListener(new PreferenceChangeListener() {
            public void preferenceChange(PreferenceChangeEvent e) {
                synchronized (log) {
                    log.append(e.getNode().name()).append(" ").append(e.getKey()).append("=").append(e.getNewValue()).append("; ");
                }
            }
        });
        p.addNodeChangeListener(new NodeChangeListener() {
            public void childAdded(NodeChangeEvent e) {
                synchronized (log) {
                    log.append("added ").append(e.getChild().name()).append("; ");
                }
            }

            public void childRemoved(NodeChangeEvent e) {
                synchronized (log) {
                    log.append("removed ").append(e.getChild().name()).append("; ");
                }
            }
        });
        p.put("a", "1");
        p.remove("a");
        p.node("child").removeNode();
        for (int i = 0; i < 100; i++) {
            synchronized (log) {
                if (log.indexOf("removed") >= 0) break;
            }
            Thread.sleep(100);
        }
        line(log.toString());
        p.removeNode();
        Preferences.userRoot().flush();
    }

    public static void main(String[] args) throws Exception {
        String what = args.length > 0 ? args[0] : "";
        Preferences p = Preferences.userRoot().node("jamiga put");
        if (what.equals("put")) {
            p.put("kept", "yes \u00e4");
            line("put");
        } else if (what.equals("get")) {
            line("kept: " + p.get("kept", "NO").length());
            p.removeNode();
        } else if (what.equals("events")) {
            p.removeNode();
            events();
        } else {
            p.removeNode();
            all();
        }
        line("DONE");
    }
}
