/*
 * Woerter.java - word statistics of a text file, with the collection
 * classes (HashMap, TreeMap, ArrayList, Collections.sort, Comparator).
 *
 * Java 1.4 source level.
 *
 *   java Woerter <file> [<count>]
 *
 * Prints the most frequent words and writes all of them, sorted
 * alphabetically, to <file>.woerter.
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

import java.io.BufferedReader;
import java.io.FileReader;
import java.io.FileWriter;
import java.io.PrintWriter;
import java.util.ArrayList;
import java.util.Collections;
import java.util.Comparator;
import java.util.HashMap;
import java.util.Iterator;
import java.util.List;
import java.util.Map;
import java.util.StringTokenizer;
import java.util.TreeMap;

public class Woerter {
    /** The texts in the language of the user, examples/texte */
    static final Texte T = new Texte("Woerter");
    public static void main(String[] args) throws Exception {
        if (args.length < 1) {
            System.out.println(T.get("usage"));
            return;
        }
        int top = args.length > 1 ? Integer.parseInt(args[1]) : 15;
        long start = System.currentTimeMillis();

        HashMap counts = new HashMap();
        int lines = 0, words = 0, chars = 0;
        BufferedReader in = new BufferedReader(new FileReader(args[0]));
        String line;
        while ((line = in.readLine()) != null) {
            lines++;
            chars += line.length();
            StringTokenizer st = new StringTokenizer(line, " \t.,;:!?\"'()[]{}<>-_/\\*=+#|&");
            while (st.hasMoreTokens()) {
                String w = st.nextToken().toLowerCase();
                if (!Character.isLetter(w.charAt(0))) continue;
                words++;
                Integer c = (Integer) counts.get(w);
                counts.put(w, new Integer(c == null ? 1 : c.intValue() + 1));
            }
        }
        in.close();

        // most frequent first, equal counts alphabetically
        List entries = new ArrayList(counts.entrySet());
        Collections.sort(entries, new Comparator() {
            public int compare(Object a, Object b) {
                Map.Entry x = (Map.Entry) a, y = (Map.Entry) b;
                int d = ((Integer) y.getValue()).intValue() - ((Integer) x.getValue()).intValue();
                return d != 0 ? d : ((String) x.getKey()).compareTo((String) y.getKey());
            }
        });

        System.out.println(T.get("counts",
            new Object[] { args[0], "" + lines, "" + words, "" + chars, "" + counts.size() }));
        System.out.println(T.get("most", "" + Math.min(top, entries.size())));
        for (int i = 0; i < top && i < entries.size(); i++) {
            Map.Entry e = (Map.Entry) entries.get(i);
            String n = String.valueOf(e.getValue());
            while (n.length() < 6) n = " " + n;
            System.out.println(n + "  " + e.getKey());
        }

        // all words alphabetically into a file
        TreeMap sorted = new TreeMap(counts);
        PrintWriter out = new PrintWriter(new FileWriter(args[0] + ".woerter"));
        for (Iterator it = sorted.entrySet().iterator(); it.hasNext();) {
            Map.Entry e = (Map.Entry) it.next();
            out.println(e.getKey() + " " + e.getValue());
        }
        out.close();
        System.out.println(T.get("all", args[0] + ".woerter", "" + (System.currentTimeMillis() - start)));
    }
}
