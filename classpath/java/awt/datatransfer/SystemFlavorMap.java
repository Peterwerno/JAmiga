/*
 * SystemFlavorMap.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package java.awt.datatransfer;

import java.util.ArrayList;
import java.util.HashMap;
import java.util.Iterator;
import java.util.List;
import java.util.Map;

/**
 * Names of the system for the kinds of data. The Amiga has none that Java
 * programs could use, so the map knows only what programs add to it, and the
 * names for Java's own ones.
 */
public final class SystemFlavorMap implements FlavorMap, FlavorTable {
    private static final String PREFIX = "JAVA_DATAFLAVOR:";

    private static FlavorMap map;

    /** Name: List of DataFlavor, and DataFlavor: List of names */
    private final HashMap flavors = new HashMap(), natives = new HashMap();

    private SystemFlavorMap() {
    }

    public static synchronized FlavorMap getDefaultFlavorMap() {
        if(map == null) map = new SystemFlavorMap();
        return map;
    }

    private static List find(HashMap m, Object key) {
        List result = new ArrayList();
        if(key != null) {
            if(m.get(key) != null) result.addAll((List)m.get(key));
            return result;
        }
        for(Iterator i = m.values().iterator(); i.hasNext(); )
            for(Iterator j = ((List)i.next()).iterator(); j.hasNext(); ) {
                Object o = j.next();
                if(!result.contains(o)) result.add(o);
            }
        return result;
    }

    private static void add(HashMap m, Object key, Object value) {
        if(key == null || value == null) throw new NullPointerException("null arguments not permitted");
        List l = (List)m.get(key);
        if(l == null) m.put(key, l = new ArrayList(2));
        if(!l.contains(value)) l.add(value);
    }

    public synchronized List getNativesForFlavor(DataFlavor flav) {
        List l = find(natives, flav);
        if(flav != null && l.isEmpty()) l.add(encodeDataFlavor(flav));
        return l;
    }

    public synchronized List getFlavorsForNative(String nat) {
        List l = find(flavors, nat);
        if(isJavaMIMEType(nat)) {
            try {
                DataFlavor f = decodeDataFlavor(nat);
                if(!l.contains(f)) l.add(f);
            }
            catch(ClassNotFoundException e) {}
        }
        return l;
    }

    public synchronized Map getNativesForFlavors(DataFlavor[] f) {
        if(f == null) f = (DataFlavor[])getFlavorsForNative(null).toArray(new DataFlavor[0]);
        Map m = new HashMap();
        for(int i = 0; i < f.length; i++) {
            List l = getNativesForFlavor(f[i]);
            if(!l.isEmpty()) m.put(f[i], l.get(0));
        }
        return m;
    }

    public synchronized Map getFlavorsForNatives(String[] n) {
        if(n == null) n = (String[])getNativesForFlavor(null).toArray(new String[0]);
        Map m = new HashMap();
        for(int i = 0; i < n.length; i++) {
            List l = getFlavorsForNative(n[i]);
            if(!l.isEmpty()) m.put(n[i], l.get(0));
        }
        return m;
    }

    public synchronized void addUnencodedNativeForFlavor(DataFlavor flav, String nat) {
        add(natives, flav, nat);
    }

    public synchronized void addFlavorForUnencodedNative(String nat, DataFlavor flav) {
        add(flavors, nat, flav);
    }

    public synchronized void setNativesForFlavor(DataFlavor flav, String[] n) {
        if(flav == null || n == null) throw new NullPointerException("null arguments not permitted");
        natives.remove(flav);
        for(int i = 0; i < n.length; i++) add(natives, flav, n[i]);
    }

    public synchronized void setFlavorsForNative(String nat, DataFlavor[] f) {
        if(nat == null || f == null) throw new NullPointerException("null arguments not permitted");
        flavors.remove(nat);
        for(int i = 0; i < f.length; i++) add(flavors, nat, f[i]);
    }

    public static String encodeJavaMIMEType(String mimeType) {
        return mimeType == null ? null : PREFIX + mimeType;
    }

    public static String encodeDataFlavor(DataFlavor flav) {
        return flav == null ? null : encodeJavaMIMEType(flav.getMimeType());
    }

    public static boolean isJavaMIMEType(String str) {
        return str != null && str.startsWith(PREFIX);
    }

    public static String decodeJavaMIMEType(String nat) {
        return isJavaMIMEType(nat) ? nat.substring(PREFIX.length()).trim() : null;
    }

    public static DataFlavor decodeDataFlavor(String nat) throws ClassNotFoundException {
        String s = decodeJavaMIMEType(nat);
        return s == null ? null : new DataFlavor(s);
    }
}
