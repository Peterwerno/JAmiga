/*
 * File:    classpath/java/util/regex/Pattern.java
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

package java.util.regex;

import java.io.IOException;
import java.io.ObjectInputStream;
import java.io.Serializable;
import java.util.ArrayList;

/**
 * A regular expression as in Java 1.4.
 *
 * The expression is translated into a small program, an array of int, which
 * Matcher.run() carries out. Jumps in it are relative, so a part can be moved
 * when a quantifier behind it needs an instruction in front of it.
 *
 * CANON_EQ is accepted, but changes nothing. (?<=x) may match any length.
 */
public final class Pattern implements Serializable {

    private static final long serialVersionUID = 5073258162644648461L;

    public static final int UNIX_LINES = 1;
    public static final int CASE_INSENSITIVE = 2;
    public static final int COMMENTS = 4;
    public static final int MULTILINE = 8;
    public static final int DOTALL = 32;
    public static final int UNICODE_CASE = 64;
    public static final int CANON_EQ = 128;

    /* ----- the instructions, with their operands ----- */

    static final int MATCH = 0;
    // one character
    static final int CHAR = 1;          // char
    static final int CHAR_ASCII = 2;    // char in lower case
    static final int CHAR_FOLD = 3;     // folded char
    static final int SET = 4;           // number of the CharSet
    static final int ANY = 5;
    static final int NOT_LINE_END = 6;
    static final int NOT_NEWLINE = 7;
    // several characters
    static final int TEXT = 8;          // offset in literals, length
    static final int TEXT_ASCII = 9;    // the same
    static final int TEXT_FOLD = 10;    // the same
    static final int BACK_REF = 11;     // group, flags
    // places
    static final int BEGIN = 12;
    static final int END = 13;
    static final int LAST_LINE_END = 14;
    static final int LAST_NEWLINE = 15;
    static final int LINE_BEGIN = 16;
    static final int LINE_BEGIN_UNIX = 17;
    static final int LINE_END = 18;
    static final int LINE_END_UNIX = 19;
    static final int WORD_BOUNDARY = 20;
    static final int NO_WORD_BOUNDARY = 21;
    static final int LAST_MATCH = 22;
    // groups; "variable" is the number of a pair of variables
    static final int OPEN = 23;         // variable
    static final int CLOSE = 24;        // variable, group * 2
    // jumps, relative to the instruction itself
    static final int JUMP = 25;         // where
    static final int TRY = 26;          // the other way: go on, later jump
    static final int TRY_JUMP = 27;     // the other way: jump, later go on
    // loops
    static final int REPEAT = 28;       // min, max, kind, next char or -1; one of CHAR ... NOT_NEWLINE follows
    static final int LOOP_INIT = 29;    // variable
    static final int LOOP = 30;         // variable, min, max, kind, where the loop ends
    // (?=x) (?!x) (?<=x) (?<!x) (?>x)
    static final int AHEAD = 31;        // variable
    static final int AHEAD_END = 32;    // variable
    static final int NOT_AHEAD = 33;    // variable, where to go on
    static final int NOT_AHEAD_END = 34; // variable
    static final int BEHIND = 35;       // variable, min, max
    static final int BEHIND_END = 36;   // variable
    static final int NOT_BEHIND = 37;   // variable, min, max, where to go on
    static final int NOT_BEHIND_END = 38; // variable
    static final int ATOMIC = 39;       // variable
    static final int ATOMIC_END = 40;   // variable

    /** The length of each instruction */
    private static final String LENGTHS =
        "\1\2\2\2\2\1\1\1" + "\3\3\3\3" + "\1\1\1\1\1\1\1\1\1\1\1" + "\2\3" + "\2\2\2" + "\5\2\6" +
        "\2\2\3\2\4\2\5\2\2\2";

    /* Kinds of loops */
    static final int GREEDY = 0, RELUCTANT = 1, POSSESSIVE = 2;

    /** No limit for the number of repetitions, or for a length */
    static final int NO_LIMIT = Integer.MAX_VALUE;

    /** @serial */
    private final String pattern;
    /** @serial */
    private int flags;

    transient int[] program;
    transient char[] literals;
    transient CharSet[] sets;
    transient int groupCount;
    /** The number of pairs of variables */
    transient int variables;
    /** The characters a match can begin with, null: any, or a match can be empty */
    transient boolean[] first;
    /** The same for characters from 256 on */
    transient boolean firstHigh;
    /** Only a match at the beginning of the text is possible */
    transient boolean anchored;

    private Pattern(String pattern, int flags) {
        this.pattern = pattern;
        this.flags = flags;
        new Compiler().compile();
    }

    /**
     * Translates a regular expression
     *
     * @param regex (String) the expression
     * @return the pattern
     * @throws PatternSyntaxException when it is not correct
     */
    public static Pattern compile(String regex) {
        return new Pattern(regex, 0);
    }

    /**
     * Translates a regular expression
     *
     * @param regex (String) the expression
     * @param flags (int) CASE_INSENSITIVE, MULTILINE, DOTALL, UNICODE_CASE, CANON_EQ, UNIX_LINES, COMMENTS
     * @return the pattern
     * @throws PatternSyntaxException when it is not correct
     */
    public static Pattern compile(String regex, int flags) {
        return new Pattern(regex, flags);
    }

    public static boolean matches(String regex, CharSequence input) {
        return compile(regex).matcher(input).matches();
    }

    public String pattern() {
        return pattern;
    }

    public String toString() {
        return pattern;
    }

    public int flags() {
        return flags;
    }

    public Matcher matcher(CharSequence input) {
        return new Matcher(this, input);
    }

    public String[] split(CharSequence input) {
        return split(input, 0);
    }

    /**
     * Splits a text at each match
     *
     * @param input (CharSequence) the text
     * @param limit (int) the largest number of parts, 0: any, without empty
     *        ones at the end, negative: any
     * @return the parts
     */
    public String[] split(CharSequence input, int limit) {
        String text = input.toString();
        ArrayList parts = new ArrayList();
        Matcher m = matcher(text);
        int from = 0;
        while((limit <= 0 || parts.size() < limit - 1) && m.find()) {
            parts.add(text.substring(from, m.start()));
            from = m.end();
        }
        if(from == 0 && parts.isEmpty()) return new String[] { text };
        parts.add(text.substring(from));
        int n = parts.size();
        if(limit == 0) {
            while(n > 0 && ((String)parts.get(n - 1)).length() == 0) n--;
        }
        return (String[])parts.subList(0, n).toArray(new String[n]);
    }

    private void readObject(ObjectInputStream in) throws IOException, ClassNotFoundException {
        in.defaultReadObject();
        new Compiler().compile();
    }

    static char lower(char c) {
        return c >= 'A' && c <= 'Z' ? (char)(c + 32) : c;
    }

    static char fold(char c) {
        return c < 128 ? lower(c) : Character.toLowerCase(Character.toUpperCase(c));
    }

    /* ----- \w, \d and \s, made when they are used first ----- */

    private static final CharSet[] known = new CharSet[6];

    /** @param c (char) one of w d s W D S */
    private static CharSet known(char c) {
        int i = "wdsWDS".indexOf(c);
        if(known[i] == null) {
            known[i] = i >= 3 ? CharSet.not(known(lower(c))) :
                CharSet.ranges(i == 0 ? "azAZ09__" : i == 1 ? "09" : "\t\r  ", false);
        }
        return known[i];
    }

    /** The names of \p{...}: their types, or their ranges */
    private static final String[] TYPE_NAMES = {
        "Cn", "Lu", "Ll", "Lt", "Lm", "Lo", "Mn", "Me", "Mc", "Nd", "Nl", "No", "Zs", "Zl", "Zp", "Cc", "Cf",
        null, "Co", "Cs", "Pd", "Ps", "Pe", "Pc", "Po", "Sm", "Sc", "Sk", "So", "Pi", "Pf"
    };
    private static final String[] RANGE_NAMES = {
        "Lower", "az", "Upper", "AZ", "ASCII", "\0\177", "Alpha", "azAZ", "Digit", "09", "Alnum", "azAZ09",
        "Punct", "!/:@[`{~", "Graph", "!~", "Print", " ~", "Blank", "  \t\t", "Cntrl", "\0\37\177\177",
        "XDigit", "09afAF", "Space", "\t\r  ", "L1", "\0\377", "all", "\0\uffff"
    };

    /**
     * Translates the expression. This follows the expression from the left to
     * the right and writes the instructions at once.
     */
    final class Compiler {
        /** The expression, with two zeros at the end */
        private char[] in;
        private int length;
        private int at;

        private int[] out = new int[32];
        private int size;
        private final StringBuffer texts = new StringBuffer();
        private final ArrayList setList = new ArrayList();

        /** The length of what the last part matches */
        private int min, max;

        Compiler() {
        }

        void compile() {
            quotes();
            alternatives();
            if(at != length) {
                throw error(peek() == ')' ? "Unmatched closing ')'" : "Unexpected internal error");
            }
            emit(MATCH);
            program = new int[size];
            System.arraycopy(out, 0, program, 0, size);
            literals = texts.toString().toCharArray();
            sets = (CharSet[])setList.toArray(new CharSet[setList.size()]);
            finish();
        }

        private PatternSyntaxException error(String text) {
            return new PatternSyntaxException(text, new String(in, 0, length), at - 1);
        }

        /* ----- reading ----- */

        /** Copies the expression; what is between \Q and \E gets backslashes */
        private void quotes() {
            String p = pattern;
            if(p.indexOf("\\Q") >= 0) {
                StringBuffer b = new StringBuffer();
                int n = p.length(), i = 0;
                while(i < n) {
                    char c = p.charAt(i++);
                    if(c != '\\' || i == n) {
                        b.append(c);
                    } else if(p.charAt(i) != 'Q') {
                        b.append(c).append(p.charAt(i++));
                    } else {
                        int end = p.indexOf("\\E", ++i);
                        if(end < 0) end = n;
                        for(int k = i; k < end; k++) {
                            c = p.charAt(k);
                            // A digit must not become part of what is before it: \1\Q2\E
                            if(k == i && c >= '0' && c <= '9') b.append("\\x3");
                            else if(c < 128 && !letter(c) && !(c >= '0' && c <= '9')) b.append('\\');
                            b.append(c);
                        }
                        i = end + 2;
                    }
                }
                p = b.toString();
            }
            length = p.length();
            in = new char[length + 2];
            p.getChars(0, length, in, 0);
        }

        private boolean letter(char c) {
            return c >= 'a' && c <= 'z' || c >= 'A' && c <= 'Z';
        }

        private boolean flag(int f) {
            return (flags & f) != 0;
        }

        private boolean lineEnd(char c) {
            return c == '\n' || !flag(UNIX_LINES) && (c == '\r' || c == '\u0085' || (c | 1) == '\u2029');
        }

        /** The next character, which is not read by this. Skips spaces and comments. */
        private char peek() {
            if(flag(COMMENTS)) {
                for(;;) {
                    char c = in[at];
                    if(c == ' ' || c >= '\t' && c <= '\r') {
                        at++;
                    } else if(c == '#') {
                        while(at < length && !lineEnd(in[at])) at++;
                    } else break;
                }
            }
            return in[at];
        }

        /** Goes on by one character and returns the one after it */
        private char next() {
            at++;
            return peek();
        }

        /** Reads a character */
        private char read() {
            char c = peek();
            at++;
            return c;
        }

        private boolean atEnd() {
            return at >= length;
        }

        /* ----- writing ----- */

        private void room(int n) {
            if(size + n > out.length) {
                int[] a = new int[(size + n) * 2];
                System.arraycopy(out, 0, a, 0, size);
                out = a;
            }
        }

        private void emit(int a) {
            room(1);
            out[size++] = a;
        }

        private void emit(int a, int b) {
            emit(a);
            emit(b);
        }

        private void emit(int a, int b, int c) {
            emit(a, b);
            emit(c);
        }

        /** Makes room for n numbers at this place, before what is there already */
        private void insert(int place, int n) {
            room(n);
            System.arraycopy(out, place, out, place + n, size - place);
            size += n;
        }

        private void insert(int place, int a, int b) {
            insert(place, 2);
            out[place] = a;
            out[place + 1] = b;
        }

        private void length(int min, int max) {
            this.min = min;
            this.max = max;
        }

        private int plus(int a, int b) {
            return a > NO_LIMIT - b ? NO_LIMIT : a + b;
        }

        private int times(int a, int b) {
            if(a == 0 || b == 0) return 0;
            return a > NO_LIMIT / b ? NO_LIMIT : a * b;
        }

        private void character(char c) {
            int op = CHAR;
            if(flag(CASE_INSENSITIVE)) {
                if(flag(UNICODE_CASE)) {
                    if(Character.toUpperCase(c) != Character.toLowerCase(c)) {
                        op = CHAR_FOLD;
                        c = fold(c);
                    }
                } else if(letter(c)) {
                    op = CHAR_ASCII;
                    c = lower(c);
                }
            }
            emit(op, c);
            length(1, 1);
        }

        private void set(CharSet s) {
            int i = setList.indexOf(s);
            if(i < 0) {
                i = setList.size();
                setList.add(s);
            }
            emit(SET, i);
            length(1, 1);
        }

        /* ----- the parts of an expression ----- */

        /** a|b|c, up to a closing parenthesis or the end */
        private void alternatives() {
            int start = size, jumps = 0, least = NO_LIMIT, most = 0;
            for(;;) {
                sequence();
                least = Math.min(least, min);
                most = Math.max(most, max);
                if(peek() != '|') break;
                next();
                insert(start, TRY, size - start + 4);
                // The jumps to the end are a list until the end is known
                emit(JUMP, jumps);
                jumps = size - 2;
                start = size;
            }
            while(jumps != 0) {
                int before = out[jumps + 1];
                out[jumps + 1] = size - jumps;
                jumps = before;
            }
            length(least, most);
        }

        private void sequence() {
            int least = 0, most = 0;
            for(;;) {
                int start = size;
                char c = peek();
                if(c == '|' || c == ')' || c == 0 && atEnd()) break;
                boolean one = false;
                switch(c) {
                    case '(':
                        if(!group()) continue;
                        break;
                    case '[':
                        next();
                        set(set(true));
                        one = true;
                        break;
                    case '^':
                        next();
                        emit(!flag(MULTILINE) ? BEGIN : flag(UNIX_LINES) ? LINE_BEGIN_UNIX : LINE_BEGIN);
                        length(0, 0);
                        break;
                    case '$':
                        next();
                        if(flag(MULTILINE)) emit(flag(UNIX_LINES) ? LINE_END_UNIX : LINE_END);
                        else emit(flag(UNIX_LINES) ? LAST_NEWLINE : LAST_LINE_END);
                        length(0, 0);
                        break;
                    case '.':
                        next();
                        emit(flag(DOTALL) ? ANY : flag(UNIX_LINES) ? NOT_NEWLINE : NOT_LINE_END);
                        length(1, 1);
                        one = true;
                        break;
                    case '*':
                    case '+':
                    case '?':
                        next();
                        throw error("Dangling meta character '" + c + "'");
                    default:
                        one = literal();
                        break;
                }
                quantifier(start, one);
                least = plus(least, min);
                most = plus(most, max);
            }
            length(least, most);
        }

        /**
         * Characters that stand for themselves, or one that begins with a
         * backslash. With a quantifier behind them the last one is left out,
         * it is read again.
         *
         * @return true for a single character or a set
         */
        private boolean literal() {
            StringBuffer b = new StringBuffer();
            int before = at;
            char c = peek();
            loop:
            for(;;) {
                switch(c) {
                    case '*':
                    case '+':
                    case '?':
                    case '{':
                        if(b.length() > 1) {
                            at = before;
                            b.setLength(b.length() - 1);
                        }
                        break loop;
                    case '$':
                    case '.':
                    case '^':
                    case '(':
                    case '[':
                    case '|':
                    case ')':
                        break loop;
                    case '\\':
                        int place = at;
                        int e = escape(false, b.length() == 0);
                        if(e < 0) {
                            if(b.length() == 0) return e == ONE;
                            at = place;
                            break loop;
                        }
                        before = place;
                        b.append((char)e);
                        c = peek();
                        continue;
                    case 0:
                        if(atEnd()) break loop;
                        break;
                }
                before = at;
                b.append(c);
                c = next();
            }
            int n = b.length();
            if(n == 1) {
                character(b.charAt(0));
                return true;
            }
            if(n > 0) {
                int op = TEXT;
                if(flag(CASE_INSENSITIVE)) {
                    boolean all = flag(UNICODE_CASE);
                    op = all ? TEXT_FOLD : TEXT_ASCII;
                    for(int i = 0; i < n; i++) b.setCharAt(i, all ? fold(b.charAt(i)) : lower(b.charAt(i)));
                }
                emit(op, texts.length(), n);
                texts.append(b.toString());
            }
            length(n, n);
            return false;
        }

        /* What escape() returns when it was no single character */
        private static final int ONE = -1, OTHER = -2;

        /**
         * Reads a backslash and what belongs to it
         *
         * @param inSet (boolean) between [ and ]
         * @param write (boolean) write the instruction when it is no character
         * @return the character, or ONE for a set (written, or in lastSet), or OTHER
         */
        private int escape(boolean inSet, boolean write) {
            at++;
            char c = in[at++];
            int op = -1;
            switch(c) {
                case '0': return octal();
                case 'a': return '\7';
                case 'c':
                    if(atEnd()) throw error("Illegal control escape sequence");
                    return read() ^ 64;
                case 'e': return '\33';
                case 'f': return '\f';
                case 'n': return '\n';
                case 'r': return '\r';
                case 't': return '\t';
                case 'v': return '\13';
                case 'u': return hex(4, "Illegal Unicode escape sequence");
                case 'x': return hex(2, "Illegal hexadecimal escape sequence");
                case 'd':
                case 'D':
                case 's':
                case 'S':
                case 'w':
                case 'W':
                    lastSet = known(c);
                    if(write && !inSet) set(lastSet);
                    return ONE;
                case 'p':
                case 'P':
                    if(!write) return ONE;
                    lastSet = property(c == 'P');
                    if(!inSet) set(lastSet);
                    return ONE;
                case 'A': op = BEGIN; break;
                case 'b': op = WORD_BOUNDARY; break;
                case 'B': op = NO_WORD_BOUNDARY; break;
                case 'G': op = LAST_MATCH; break;
                case 'Z': op = flag(UNIX_LINES) ? LAST_NEWLINE : LAST_LINE_END; break;
                case 'z': op = END; break;
                default:
                    if(c >= '1' && c <= '9' && !inSet) {
                        if(write) reference(c - '0');
                        return OTHER;
                    }
                    if(letter(c) || c >= '1' && c <= '9') throw error("Illegal/unsupported escape sequence");
                    return c;
            }
            if(inSet) throw error("Illegal/unsupported escape sequence");
            if(write) {
                emit(op);
                length(0, 0);
            }
            return OTHER;
        }

        private CharSet lastSet;

        /** \1 or \12, when there are as many groups so far */
        private void reference(int group) {
            for(;;) {
                char c = peek();
                if(c < '0' || c > '9' || group * 10 + c - '0' > groupCount) break;
                group = group * 10 + c - '0';
                at++;
            }
            emit(BACK_REF, group, flags & (CASE_INSENSITIVE | UNICODE_CASE));
            length(0, NO_LIMIT);
        }

        private int octal() {
            int n = read() - '0';
            if(n < 0 || n > 7) throw error("Illegal octal escape sequence");
            for(int i = 0; i < 2; i++) {
                int m = peek() - '0';
                if(m < 0 || m > 7 || n > 31) break;
                n = n * 8 + m;
                at++;
            }
            return n;
        }

        private int hex(int digits, String message) {
            int n = 0;
            while(--digits >= 0) {
                char c = read();
                int m = c < 128 ? Character.digit(c, 16) : -1;
                if(m < 0) throw error(message);
                n = n * 16 + m;
            }
            return n;
        }

        /** What is behind \p */
        private CharSet property(boolean not) {
            String name;
            char c = peek();
            if(c != '{') {
                name = String.valueOf(c);
                at++;
            } else {
                int from = ++at;
                while(at < length && in[at] != '}') at++;
                if(at++ >= length) throw error("Unclosed character family");
                if(at - 1 == from) throw error("Empty character family");
                name = new String(in, from, at - 1 - from);
            }
            CharSet s;
            if(name.startsWith("In")) {
                s = block(name.substring(2));
            } else {
                s = property(name.startsWith("Is") ? name.substring(2) : name);
                if(s == null) throw error("Unknown character property name {" + name + "}");
            }
            return not ? CharSet.not(s) : s;
        }

        private CharSet property(String name) {
            for(int i = 0; i < RANGE_NAMES.length; i += 2) {
                if(RANGE_NAMES[i].equals(name)) return CharSet.ranges(RANGE_NAMES[i + 1], false);
            }
            int types = 0;
            if(name.equals("LC")) {
                types = 1 << Character.UPPERCASE_LETTER | 1 << Character.LOWERCASE_LETTER | 1 << Character.TITLECASE_LETTER;
            } else {
                boolean digits = name.equals("LD");
                if(digits) {
                    name = "L";
                    types = 1 << Character.DECIMAL_DIGIT_NUMBER;
                }
                // L means all that begin with L
                for(int i = 0; i < TYPE_NAMES.length; i++) {
                    if(TYPE_NAMES[i] != null && name.length() > 0 && TYPE_NAMES[i].startsWith(name)) types |= 1 << i;
                }
            }
            return types == 0 ? null : CharSet.types(types);
        }

        /** \p{InGreek}: all blocks begin at a multiple of 16 */
        private CharSet block(String name) {
            String wanted = blockName(name);
            int from = -1, to = 0;
            for(int c = 0; c < 65536; c += 16) {
                Character.UnicodeBlock b = Character.UnicodeBlock.of((char)c);
                if(b != null && blockName(b.toString()).equals(wanted)) {
                    if(from < 0) from = c;
                    to = c + 15;
                }
            }
            if(from < 0) throw error("Unknown character block name {" + name + "}");
            return CharSet.ranges("" + (char)from + (char)to, false);
        }

        /** The name without spaces, hyphens and underscores, in upper case */
        private String blockName(String name) {
            StringBuffer b = new StringBuffer();
            for(int i = 0; i < name.length(); i++) {
                char c = name.charAt(i);
                if(c != ' ' && c != '-' && c != '_') b.append(Character.toUpperCase(c));
            }
            return b.toString();
        }

        /* ----- [...] ----- */

        /**
         * Reads a set; the opening bracket is read already
         *
         * @param whole (boolean) read the closing bracket, too; otherwise
         *        this is the part behind &&
         */
        private CharSet set(boolean whole) {
            CharSet set = null;
            // Single characters and ranges, not yet in the set
            StringBuffer ranges = new StringBuffer();
            boolean not = false, empty = true;
            if(whole && peek() == '^' && in[at - 1] == '[') {
                not = true;
                next();
            }
            for(;;) {
                char c = peek();
                if(c == '[') {
                    next();
                    set = add(set, ranges, not);
                    CharSet s = set(true);
                    set = set == null ? s : CharSet.or(set, s);
                    empty = false;
                    continue;
                }
                if(c == '&' && in[at + 1] == '&') {
                    at++;
                    c = next();
                    set = add(set, ranges, not);
                    CharSet right = null;
                    while(c != ']' && c != '&') {
                        CharSet s;
                        if(c == '[') {
                            next();
                            s = set(true);
                            right = right == null ? s : CharSet.or(right, s);
                        } else {
                            right = set(false);
                        }
                        c = peek();
                    }
                    if(right != null) set = set == null ? right : CharSet.and(set, right);
                    else if(set == null) throw error("Bad class syntax");
                    empty = false;
                    continue;
                }
                if(c == 0 && atEnd()) throw error("Unclosed character class");
                if(c == ']' && !empty) {
                    if(whole) next();
                    return add(set, ranges, not);
                }
                empty = false;
                int from;
                if(c == '\\') {
                    from = escape(true, true);
                    if(from < 0) {
                        CharSet s = lastSet;
                        set = add(set, ranges, not);
                        if(not) set = set == null ? CharSet.not(s) : CharSet.minus(set, s);
                        else set = set == null ? s : CharSet.or(set, s);
                        continue;
                    }
                } else {
                    from = c;
                    next();
                }
                int to = from;
                if(peek() == '-') {
                    char end = in[at + 1];
                    if(end != '[' && end != ']') {
                        c = next();
                        if(c == '\\') {
                            to = escape(true, true);
                        } else {
                            to = c;
                            next();
                        }
                        if(to < from) throw error("Illegal character range");
                    }
                }
                ranges.append((char)from).append((char)to);
                if(flag(CASE_INSENSITIVE) && !flag(UNICODE_CASE)) {
                    both(ranges, Math.max(from, 'a'), Math.min(to, 'z'), -32);
                    both(ranges, Math.max(from, 'A'), Math.min(to, 'Z'), 32);
                }
            }
        }

        private void both(StringBuffer ranges, int from, int to, int distance) {
            if(from <= to) ranges.append((char)(from + distance)).append((char)(to + distance));
        }

        /** Adds the ranges to the set, or takes them out, and forgets them */
        private CharSet add(CharSet set, StringBuffer ranges, boolean not) {
            if(ranges.length() == 0) return set;
            CharSet s = CharSet.ranges(ranges.toString(), flag(CASE_INSENSITIVE) && flag(UNICODE_CASE));
            ranges.setLength(0);
            if(not) return set == null ? CharSet.not(s) : CharSet.minus(set, s);
            return set == null ? s : CharSet.or(set, s);
        }

        /* ----- (...) ----- */

        /** @return false when it was only (?i) */
        private boolean group() {
            int save = flags, start = size, v = variables;
            char c = next();
            if(c != '?') {
                int group = ++groupCount;
                variables++;
                emit(OPEN, v);
                alternatives();
                emit(CLOSE, v, group * 2);
            } else {
                c = in[at + 1];
                at += 2;
                switch(c) {
                    case ':':
                        alternatives();
                        break;
                    case '>':
                        variables++;
                        emit(ATOMIC, v);
                        alternatives();
                        emit(ATOMIC_END, v);
                        break;
                    case '=':
                        variables++;
                        emit(AHEAD, v);
                        alternatives();
                        emit(AHEAD_END, v);
                        length(0, 0);
                        break;
                    case '!':
                        variables++;
                        emit(NOT_AHEAD, v, 0);
                        alternatives();
                        emit(NOT_AHEAD_END, v);
                        out[start + 2] = size - start;
                        length(0, 0);
                        break;
                    case '<':
                        c = read();
                        if(c != '=' && c != '!') throw error("Unknown look-behind group");
                        variables++;
                        emit(c == '=' ? BEHIND : NOT_BEHIND, v);
                        emit(0, 0);
                        if(c == '!') emit(0);
                        alternatives();
                        emit(c == '=' ? BEHIND_END : NOT_BEHIND_END, v);
                        out[start + 2] = min;
                        out[start + 3] = max;
                        if(c == '!') out[start + 4] = size - start;
                        length(0, 0);
                        break;
                    case '$':
                    case '@':
                        throw error("Unknown group type");
                    default:
                        at--;
                        inlineFlags();
                        c = read();
                        if(c == ')') return false;
                        if(c != ':') throw error("Unknown inline modifier");
                        alternatives();
                        break;
                }
            }
            if(read() != ')') throw error("Unclosed group");
            flags = save;
            return true;
        }

        /** The letters in (?i-s) */
        private void inlineFlags() {
            boolean on = true;
            char c = peek();
            for(;;) {
                int f;
                switch(c) {
                    case 'i': f = CASE_INSENSITIVE; break;
                    case 'm': f = MULTILINE; break;
                    case 's': f = DOTALL; break;
                    case 'd': f = UNIX_LINES; break;
                    case 'u': f = UNICODE_CASE; break;
                    case 'x': f = COMMENTS; break;
                    case '-':
                        if(!on) return;
                        on = false;
                        f = 0;
                        break;
                    default: return;
                }
                if(on) flags |= f;
                else flags &= ~f;
                c = next();
            }
        }

        /* ----- quantifiers ----- */

        /**
         * Reads * + ? {2,3} with ? or + behind it, if there is one, and turns
         * the last part into a loop
         *
         * @param start (int) where the last part begins
         * @param one (boolean) it is one of CHAR ... NOT_NEWLINE
         */
        private void quantifier(int start, boolean one) {
            int least, most;
            switch(peek()) {
                case '*': least = 0; most = NO_LIMIT; next(); break;
                case '+': least = 1; most = NO_LIMIT; next(); break;
                case '?': least = 0; most = 1; next(); break;
                case '{':
                    char c = in[at + 1];
                    if(c < '0' || c > '9') throw error("Illegal repetition");
                    at++;
                    least = most = number();
                    if(peek() == ',') {
                        c = next();
                        most = c == '}' ? NO_LIMIT : number();
                    }
                    if(read() != '}') throw error("Unclosed counted closure");
                    if(least < 0 || most < least) throw error("Illegal repetition range");
                    break;
                default: return;
            }
            int kind = GREEDY;
            if(peek() == '?') {
                kind = RELUCTANT;
                next();
            } else if(peek() == '+') {
                kind = POSSESSIVE;
                next();
            }
            int partMin = min;
            length(times(min, least), times(max, most));
            if(size == start) return;
            if(most == 0) {
                size = start;
            } else if(one) {
                if(least == 1 && most == 1) return;
                insert(start, 5);
                out[start] = REPEAT;
                out[start + 1] = least;
                out[start + 2] = most;
                out[start + 3] = kind;
            } else {
                loop(start, least, most, kind, partMin > 0);
            }
        }

        /** Reads a number, -1 when it is too large */
        private int number() {
            long n = 0;
            for(;;) {
                char c = peek();
                if(c < '0' || c > '9') return n > NO_LIMIT ? -1 : (int)n;
                if(n <= NO_LIMIT) n = n * 10 + c - '0';
                next();
            }
        }

        private void loop(int start, int least, int most, int kind, boolean neverEmpty) {
            if(kind == POSSESSIVE) {
                // Neither the loop nor what is in it is tried in another way later
                atomic(start);
                loop(start, least, most, GREEDY, neverEmpty);
                atomic(start);
                return;
            }
            if(least == 1 && most == 1) return;
            int n = size - start;
            int go = kind == GREEDY ? TRY : TRY_JUMP;
            if(least == 0 && most == 1) {
                insert(start, go, n + 2);
            } else if(neverEmpty && least <= 1 && most == NO_LIMIT) {
                emit(kind == GREEDY ? TRY_JUMP : TRY, -n);
                if(least == 0) insert(start, go, n + 4);
            } else {
                int v = variables++;
                emit(JUMP, -n - 6);
                insert(start, 8);
                out[start] = LOOP_INIT;
                out[start + 1] = v;
                out[start + 2] = LOOP;
                out[start + 3] = v;
                out[start + 4] = least;
                out[start + 5] = most;
                out[start + 6] = kind;
                out[start + 7] = n + 8;
            }
        }

        private void atomic(int start) {
            int v = variables++;
            insert(start, ATOMIC, v);
            emit(ATOMIC_END, v);
        }

        /* ----- what makes the search faster ----- */

        private void finish() {
            int[] p = program;
            for(int pc = 0; pc < p.length; pc += LENGTHS.charAt(p[pc])) {
                if(p[pc] == REPEAT) p[pc + 4] = nextChar(pc + 5 + LENGTHS.charAt(p[pc + 5]));
            }
            int pc = 0;
            while(p[pc] == OPEN) pc += 2;
            anchored = p[pc] == BEGIN;
            first = new boolean[256];
            steps = 100;
            if(!collect(0)) first = null;
        }

        /** @return the character that must come at this place in the program, -1: not known */
        private int nextChar(int pc) {
            for(;;) {
                switch(program[pc]) {
                    case OPEN:
                    case CLOSE:
                        pc += LENGTHS.charAt(program[pc]);
                        break;
                    case JUMP:
                        if(program[pc + 1] < 0) return -1;
                        pc += program[pc + 1];
                        break;
                    case CHAR: return program[pc + 1];
                    case TEXT: return literals[program[pc + 1]];
                    default: return -1;
                }
            }
        }

        private int steps;

        /**
         * Collects the characters that can come first
         *
         * @param pc (int) where to begin in the program
         * @return false when nothing is known
         */
        private boolean collect(int pc) {
            for(;;) {
                if(--steps < 0) return false;
                int[] p = program;
                switch(p[pc]) {
                    case CHAR:
                        collectChar((char)p[pc + 1]);
                        return true;
                    case TEXT:
                        collectChar(literals[p[pc + 1]]);
                        return true;
                    case CHAR_ASCII:
                    case TEXT_ASCII:
                        char c = p[pc] == CHAR_ASCII ? (char)p[pc + 1] : literals[p[pc + 1]];
                        collectChar(c);
                        if(letter(c)) collectChar((char)(c - 32));
                        return true;
                    case SET:
                        boolean[] low = sets[p[pc + 1]].low;
                        for(int i = 0; i < 256; i++) if(low[i]) first[i] = true;
                        firstHigh = true;
                        return true;
                    case BEGIN:
                    case LINE_BEGIN:
                    case LINE_BEGIN_UNIX:
                    case WORD_BOUNDARY:
                    case NO_WORD_BOUNDARY:
                    case LAST_MATCH:
                    case OPEN:
                    case CLOSE:
                    case LOOP_INIT:
                    case ATOMIC:
                    case ATOMIC_END:
                        break;
                    case JUMP:
                        pc += p[pc + 1];
                        continue;
                    case TRY:
                    case TRY_JUMP:
                        if(!collect(pc + p[pc + 1])) return false;
                        break;
                    case REPEAT:
                        if(p[pc + 1] > 0) {
                            pc += 5;
                            continue;
                        }
                        if(!collect(pc + 5)) return false;
                        pc += 5 + LENGTHS.charAt(p[pc + 5]);
                        continue;
                    case LOOP:
                        // A round of the loop can be empty: then it ends
                        if(!collect(pc + p[pc + 5])) return false;
                        break;
                    default: return false;
                }
                pc += LENGTHS.charAt(p[pc]);
            }
        }

        private void collectChar(char c) {
            if(c < 256) first[c] = true;
            else firstHigh = true;
        }
    }
}
