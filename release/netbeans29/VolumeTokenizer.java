// Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).

import java.util.ArrayList;
import java.util.List;
import java.util.NoSuchElementException;
import java.util.StringTokenizer;

/**
 * Ant and NetBeans cut a class path at each colon. On the Amiga there is one in
 * the path itself (/Work:/Java/x.jar), and a comma is between two of them.
 * Paths.java puts this class in place of StringTokenizer.
 */
public class VolumeTokenizer extends StringTokenizer {
    private final List<String> tokens = new ArrayList<>();
    private int next;

    public VolumeTokenizer(String text, String separators, boolean all) {
        super(text, separators, all);
        if(!separators.equals(":;") && !separators.equals(";:")) {
            while(super.hasMoreTokens()) tokens.add(super.nextToken());
            return;
        }
        int start = 0;
        for(int i = 0; i <= text.length(); i++) {
            char c = i < text.length() ? text.charAt(i) : ';';

            if(c != ':' && c != ';' && c != ',') continue;
            if(c == ':' && volume(text.substring(start, i).trim())) continue;
            if(i > start) tokens.add(text.substring(start, i));
            if(all && i < text.length()) tokens.add(c == ',' ? ";" : text.substring(i, i + 1));
            start = i + 1;
        }
    }

    public VolumeTokenizer(String text, String separators) { this(text, separators, false); }

    public VolumeTokenizer(String text) { this(text, " \t\n\r\f", false); }

    /** "/Work", and then the colon */
    private static boolean volume(String name) {
        return name.length() > 1 && name.charAt(0) == '/' && name.indexOf('/', 1) < 0 && name.indexOf(':') < 0;
    }

    @Override public boolean hasMoreTokens() { return next < tokens.size(); }
    @Override public boolean hasMoreElements() { return hasMoreTokens(); }
    @Override public int countTokens() { return tokens.size() - next; }
    @Override public Object nextElement() { return nextToken(); }

    @Override public String nextToken() {
        if(!hasMoreTokens()) throw new NoSuchElementException();
        return tokens.get(next++);
    }
}
