/*
 * File:    classpath/java/util/regex/Matcher.java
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

/**
 * Applies a pattern to a text.
 *
 * run() carries out the program of the pattern. Where there is another way to
 * go on it notes that on a stack of its own, an array: so neither the length
 * of the text nor the loops in the pattern need space on the stack of the
 * thread. The array also keeps the old values of groups and variables, which
 * must come back when the other way is tried.
 */
public final class Matcher {

    private final Pattern pattern;
    private final int[] program;

    private String input;
    private char[] text;
    private int length;

    /** Begin and end of each group, 0 is the whole match */
    private final int[] groups;
    /** The variables of the program, in pairs */
    private final int[] vars;
    /** Three numbers each: what to do, and two values for it */
    private int[] stack = new int[48];

    /** The groups are those of a match */
    private boolean matched;
    /** The end of the last match */
    private int last;
    /** For \G: the end of the match before, -1: there was none */
    private int lastEnd;
    private int appended;

    Matcher(Pattern pattern, CharSequence input) {
        this.pattern = pattern;
        program = pattern.program;
        groups = new int[pattern.groupCount * 2 + 2];
        vars = new int[pattern.variables * 2];
        reset(input);
    }

    public Pattern pattern() {
        return pattern;
    }

    public Matcher reset() {
        matched = false;
        last = 0;
        lastEnd = -1;
        appended = 0;
        return this;
    }

    public Matcher reset(CharSequence input) {
        this.input = input.toString();
        text = this.input.toCharArray();
        length = text.length;
        return reset();
    }

    /* ----- the last match ----- */

    private void check() {
        if(!matched) throw new IllegalStateException("No match available");
    }

    private void check(int group) {
        check();
        if(group < 0 || group > pattern.groupCount) throw new IndexOutOfBoundsException("No group " + group);
    }

    public int start() {
        check();
        return groups[0];
    }

    public int start(int group) {
        check(group);
        return groups[group * 2];
    }

    public int end() {
        check();
        return groups[1];
    }

    public int end(int group) {
        check(group);
        return groups[group * 2 + 1];
    }

    public String group() {
        return group(0);
    }

    public String group(int group) {
        check(group);
        int from = groups[group * 2];
        return from < 0 ? null : input.substring(from, groups[group * 2 + 1]);
    }

    public int groupCount() {
        return pattern.groupCount;
    }

    /* ----- matching ----- */

    public boolean matches() {
        return match(0, true, true);
    }

    public boolean lookingAt() {
        return match(0, true, false);
    }

    public boolean find() {
        int from = last;
        // Behind an empty match
        if(matched && groups[0] == from) from++;
        if(from > length) {
            matched = false;
            return false;
        }
        return match(from, false, false);
    }

    public boolean find(int start) {
        if(start < 0 || start > length) throw new IndexOutOfBoundsException("Illegal start index");
        reset();
        return match(start, false, false);
    }

    /**
     * @param from (int) where to begin
     * @param here (boolean) only there, do not search
     * @param all (boolean) the match must reach to the end
     */
    private boolean match(int from, boolean here, boolean all) {
        int[] g = groups;
        clear();
        if(lastEnd < 0) lastEnd = from;
        int end = -1;
        if(here) {
            end = run(from, all);
        } else {
            boolean[] first = pattern.first;
            boolean high = pattern.firstHigh;
            char[] t = text;
            int n = length;
            for(; from <= n; from++) {
                if(first != null) {
                    while(from < n) {
                        char c = t[from];
                        if(c < 256 ? first[c] : high) break;
                        from++;
                    }
                    if(from == n) break;
                }
                end = run(from, false);
                if(end >= 0 || pattern.anchored) break;
                // run() does not put the old values back when it gives up
                if(g.length > 2) clear();
            }
        }
        matched = end >= 0;
        if(matched) {
            g[0] = from;
            g[1] = last = end;
        }
        lastEnd = last;
        return matched;
    }

    private void clear() {
        int[] g = groups;
        for(int i = g.length - 1; i >= 0; i--) g[i] = -1;
    }

    /* On the stack: a number below 0 stands for old values of a group or, from
       VARS on, of variables. Another one is an instruction to go on with, at
       the place that follows; with AGAIN it is the instruction itself that
       has more to try. */
    private static final int VARS = 1 << 28, AGAIN = 1 << 29;

    private int[] grow() {
        int[] a = new int[stack.length * 2];
        System.arraycopy(stack, 0, a, 0, stack.length);
        return stack = a;
    }

    /**
     * Carries out the program
     *
     * @param pos (int) where in the text
     * @param all (boolean) the match must reach to the end
     * @return the end of the match, -1: none
     */
    private int run(int pos, boolean all) {
        final int[] p = program, g = groups, v = vars;
        final char[] t = text;
        final int n = length;
        int[] s = stack;
        int sp = 0, pc = 0;
        for(;;) {
            // Each instruction goes on with "continue", or it ends the
            // switch: then it does not match
            if(sp + 9 > s.length) s = grow();
            step:
            switch(p[pc]) {
                case Pattern.MATCH:
                    if(all && pos != n) break;
                    return pos;

                case Pattern.CHAR:
                    if(pos == n || t[pos] != p[pc + 1]) break;
                    pos++;
                    pc += 2;
                    continue;
                case Pattern.CHAR_ASCII:
                case Pattern.CHAR_FOLD:
                case Pattern.SET:
                    if(pos == n || several(pc, pos, pos + 1) == pos) break;
                    pos++;
                    pc += 2;
                    continue;
                case Pattern.ANY:
                case Pattern.NOT_LINE_END:
                case Pattern.NOT_NEWLINE:
                    if(pos == n || several(pc, pos, pos + 1) == pos) break;
                    pos++;
                    pc++;
                    continue;

                case Pattern.TEXT: {
                    int k = p[pc + 1], end = pos + p[pc + 2];
                    if(end > n) break;
                    char[] l = pattern.literals;
                    while(pos < end) if(t[pos++] != l[k++]) break step;
                    pc += 3;
                    continue;
                }
                case Pattern.TEXT_ASCII:
                case Pattern.TEXT_FOLD: {
                    int k = p[pc + 1], end = pos + p[pc + 2];
                    if(end > n) break;
                    char[] l = pattern.literals;
                    boolean ascii = p[pc] == Pattern.TEXT_ASCII;
                    while(pos < end) {
                        char c = t[pos++];
                        if((ascii ? Pattern.lower(c) : Pattern.fold(c)) != l[k++]) break step;
                    }
                    pc += 3;
                    continue;
                }
                case Pattern.BACK_REF: {
                    int i = p[pc + 1] * 2;
                    if(i >= g.length || g[i] < 0) break;
                    int len = g[i + 1] - g[i];
                    if(len > n - pos || !same(g[i], pos, len, p[pc + 2])) break;
                    pos += len;
                    pc += 3;
                    continue;
                }

                case Pattern.BEGIN:
                    if(pos != 0) break;
                    pc++;
                    continue;
                case Pattern.END:
                    if(pos != n) break;
                    pc++;
                    continue;
                case Pattern.WORD_BOUNDARY:
                    if(word(pos - 1) == word(pos)) break;
                    pc++;
                    continue;
                case Pattern.NO_WORD_BOUNDARY:
                    if(word(pos - 1) != word(pos)) break;
                    pc++;
                    continue;
                case Pattern.LAST_MATCH:
                    if(pos != lastEnd) break;
                    pc++;
                    continue;
                case Pattern.LAST_LINE_END:
                case Pattern.LAST_NEWLINE:
                case Pattern.LINE_BEGIN:
                case Pattern.LINE_BEGIN_UNIX:
                case Pattern.LINE_END:
                case Pattern.LINE_END_UNIX:
                    if(!line(p[pc], pos)) break;
                    pc++;
                    continue;

                case Pattern.OPEN: {
                    int i = p[pc + 1] * 2;
                    // Nothing to come back to: no need to keep the old value
                    if(sp != 0) {
                        s[sp] = ~(VARS + i);
                        s[sp + 1] = v[i];
                        s[sp + 2] = v[i + 1];
                        sp += 3;
                    }
                    v[i] = pos;
                    pc += 2;
                    continue;
                }
                case Pattern.CLOSE: {
                    int i = p[pc + 2];
                    if(sp != 0) {
                        s[sp] = ~i;
                        s[sp + 1] = g[i];
                        s[sp + 2] = g[i + 1];
                        sp += 3;
                    }
                    g[i] = v[p[pc + 1] * 2];
                    g[i + 1] = pos;
                    pc += 3;
                    continue;
                }

                case Pattern.JUMP:
                    pc += p[pc + 1];
                    continue;
                case Pattern.TRY: {
                    int other = pc + p[pc + 1];
                    pc += 2;
                    // The usual case in a|b|c: the first character is a wrong one
                    if(p[pc] == Pattern.CHAR && (pos == n || t[pos] != p[pc + 1])) {
                        pc = other;
                        continue;
                    }
                    s[sp] = other;
                    s[sp + 1] = pos;
                    sp += 3;
                    continue;
                }
                case Pattern.TRY_JUMP:
                    s[sp] = pc + 2;
                    s[sp + 1] = pos;
                    sp += 3;
                    pc += p[pc + 1];
                    continue;

                case Pattern.REPEAT: {
                    int least = p[pc + 1], most = p[pc + 2], kind = p[pc + 3], c = p[pc + 4];
                    if(least > n - pos) break;
                    int end = most > n - pos ? n : pos + most;
                    int next = pc + 5 + (p[pc + 5] <= Pattern.SET ? 2 : 1);
                    least += pos;
                    if(kind == Pattern.RELUCTANT) {
                        if(several(pc + 5, pos, least) != least) break;
                        pos = least;
                        if(pos < end) {
                            s[sp] = AGAIN + pc;
                            s[sp + 1] = pos;
                            s[sp + 2] = end;
                            sp += 3;
                        }
                        pc = next;
                        continue;
                    }
                    end = several(pc + 5, pos, end);
                    if(end < least) break;
                    pos = end;
                    if(kind == Pattern.GREEDY) {
                        if(c >= 0) {
                            while(pos >= least && (pos == n || t[pos] != c)) pos--;
                            if(pos < least) break;
                        }
                        if(pos > least) {
                            s[sp] = AGAIN + pc;
                            s[sp + 1] = least;
                            s[sp + 2] = pos - 1;
                            sp += 3;
                        }
                    }
                    pc = next;
                    continue;
                }

                case Pattern.LOOP_INIT: {
                    int i = p[pc + 1] * 2;
                    if(sp != 0) {
                        s[sp] = ~(VARS + i);
                        s[sp + 1] = v[i];
                        s[sp + 2] = v[i + 1];
                        sp += 3;
                    }
                    v[i] = 0;
                    pc += 2;
                    continue;
                }
                case Pattern.LOOP: {
                    int i = p[pc + 1] * 2, count = v[i];
                    if(count > 0 && v[i + 1] == pos || count >= p[pc + 3]) {
                        // The last round was empty, or it was the last one
                        pc += p[pc + 5];
                        continue;
                    }
                    if(count >= p[pc + 2]) {
                        if(p[pc + 4] == Pattern.RELUCTANT) {
                            s[sp] = AGAIN + pc;
                            s[sp + 1] = pos;
                            sp += 3;
                            pc += p[pc + 5];
                            continue;
                        }
                        s[sp] = pc + p[pc + 5];
                        s[sp + 1] = pos;
                        sp += 3;
                    }
                    if(sp != 0) {
                        s[sp] = ~(VARS + i);
                        s[sp + 1] = count;
                        s[sp + 2] = v[i + 1];
                        sp += 3;
                    }
                    v[i] = count + 1;
                    v[i + 1] = pos;
                    pc += 6;
                    continue;
                }

                case Pattern.ATOMIC:
                case Pattern.AHEAD:
                case Pattern.NOT_AHEAD:
                case Pattern.BEHIND:
                case Pattern.NOT_BEHIND: {
                    // The variables: the height of the stack, and the place
                    int i = p[pc + 1] * 2;
                    s[sp] = ~(VARS + i);
                    s[sp + 1] = v[i];
                    s[sp + 2] = v[i + 1];
                    sp += 3;
                    v[i] = sp;
                    v[i + 1] = pos;
                    switch(p[pc]) {
                        case Pattern.NOT_AHEAD:
                            s[sp] = pc + p[pc + 2];
                            s[sp + 1] = pos;
                            sp += 3;
                            pc += 3;
                            continue;
                        case Pattern.BEHIND:
                        case Pattern.NOT_BEHIND: {
                            boolean not = p[pc] == Pattern.NOT_BEHIND;
                            if(not) {
                                s[sp] = pc + p[pc + 4];
                                s[sp + 1] = pos;
                                sp += 3;
                            }
                            int far = Math.max(pos - p[pc + 3], 0);
                            pos -= p[pc + 2];
                            if(pos < far) break step;
                            if(pos > far) {
                                s[sp] = AGAIN + pc;
                                s[sp + 1] = far;
                                s[sp + 2] = pos - 1;
                                sp += 3;
                            }
                            pc += not ? 5 : 4;
                            continue;
                        }
                        default:
                            pc += 2;
                            continue;
                    }
                }
                case Pattern.ATOMIC_END:
                    sp = v[p[pc + 1] * 2];
                    pc += 2;
                    continue;
                case Pattern.AHEAD_END:
                    sp = v[p[pc + 1] * 2];
                    pos = v[p[pc + 1] * 2 + 1];
                    pc += 2;
                    continue;
                case Pattern.NOT_AHEAD_END:
                    sp = v[p[pc + 1] * 2];
                    break;
                case Pattern.BEHIND_END:
                    if(pos != v[p[pc + 1] * 2 + 1]) break;
                    sp = v[p[pc + 1] * 2];
                    pc += 2;
                    continue;
                case Pattern.NOT_BEHIND_END:
                    if(pos == v[p[pc + 1] * 2 + 1]) sp = v[p[pc + 1] * 2];
                    break;
            }

            // No match: back to the last place with another way
            back:
            for(;;) {
                if(sp == 0) return -1;
                sp -= 3;
                int what = s[sp], a = s[sp + 1], b = s[sp + 2];
                if(what < 0) {
                    what = ~what;
                    if(what >= VARS) {
                        v[what - VARS] = a;
                        v[what - VARS + 1] = b;
                    } else {
                        g[what] = a;
                        g[what + 1] = b;
                    }
                    continue;
                }
                if(what < AGAIN) {
                    pc = what;
                    pos = a;
                    break;
                }
                pc = what - AGAIN;
                switch(p[pc]) {
                    case Pattern.REPEAT: {
                        int c = p[pc + 4];
                        if(p[pc + 3] == Pattern.GREEDY) {
                            // One less, from b down to a
                            if(c >= 0) {
                                while(b >= a && t[b] != c) b--;
                                if(b < a) continue back;
                            }
                            pos = b;
                            if(b > a) {
                                s[sp + 2] = b - 1;
                                sp += 3;
                            }
                        } else {
                            // One more, from a up to b
                            pos = a + 1;
                            if(c >= 0) {
                                while(pos <= b && (pos == n || t[pos] != c)) pos++;
                                if(pos > b) continue back;
                            }
                            if(several(pc + 5, a, pos) != pos) continue back;
                            if(pos < b) {
                                s[sp + 1] = pos;
                                sp += 3;
                            }
                        }
                        pc += 5 + (p[pc + 5] <= Pattern.SET ? 2 : 1);
                        break back;
                    }
                    case Pattern.LOOP: {
                        // One more round
                        int i = p[pc + 1] * 2;
                        if(sp != 0) {
                            s[sp] = ~(VARS + i);
                            s[sp + 1] = v[i];
                            s[sp + 2] = v[i + 1];
                            sp += 3;
                        }
                        v[i]++;
                        v[i + 1] = pos = a;
                        pc += 6;
                        break back;
                    }
                    default:
                        // (?<=x): begin further to the left
                        pos = b;
                        if(b > a) {
                            s[sp + 2] = b - 1;
                            sp += 3;
                        }
                        pc += p[pc] == Pattern.NOT_BEHIND ? 5 : 4;
                        break back;
                }
            }
        }
    }

    /**
     * How often does an instruction for one character match?
     *
     * @param pc (int) the instruction
     * @param pos (int) where in the text
     * @param end (int) where to stop
     * @return the place behind the last one that matches
     */
    private int several(int pc, int pos, int end) {
        final char[] t = text;
        int x = program[pc + 1];
        switch(program[pc]) {
            case Pattern.CHAR:
                while(pos < end && t[pos] == x) pos++;
                break;
            case Pattern.CHAR_ASCII:
                while(pos < end && Pattern.lower(t[pos]) == x) pos++;
                break;
            case Pattern.CHAR_FOLD:
                while(pos < end && Pattern.fold(t[pos]) == x) pos++;
                break;
            case Pattern.SET: {
                CharSet set = pattern.sets[x];
                boolean[] low = set.low;
                while(pos < end) {
                    char c = t[pos];
                    if(!(c < 256 ? low[c] : set.has(c))) break;
                    pos++;
                }
                break;
            }
            case Pattern.ANY: return end;
            case Pattern.NOT_LINE_END:
                while(pos < end) {
                    char c = t[pos];
                    if(c <= '\r' ? c == '\n' || c == '\r' : c >= '\u0085' && (c == '\u0085' || (c | 1) == '\u2029')) break;
                    pos++;
                }
                break;
            default:
                while(pos < end && t[pos] != '\n') pos++;
                break;
        }
        return pos;
    }

    private boolean same(int a, int b, int count, int flags) {
        char[] t = text;
        while(--count >= 0) {
            char x = t[a++], y = t[b++];
            if(x == y) continue;
            if((flags & Pattern.CASE_INSENSITIVE) == 0) return false;
            if((flags & Pattern.UNICODE_CASE) != 0 ? Pattern.fold(x) != Pattern.fold(y) : Pattern.lower(x) != Pattern.lower(y)) return false;
        }
        return true;
    }

    private boolean word(int pos) {
        if(pos < 0 || pos >= length) return false;
        char c = text[pos];
        if(c < 128) return c >= 'a' && c <= 'z' || c >= 'A' && c <= 'Z' || c >= '0' && c <= '9' || c == '_';
        if(Character.getType(c) == Character.NON_SPACING_MARK) {
            // An accent belongs to the letter before it
            while(--pos >= 0) {
                c = text[pos];
                if(Character.isLetterOrDigit(c)) return true;
                if(Character.getType(c) != Character.NON_SPACING_MARK) return false;
            }
            return false;
        }
        return Character.isLetterOrDigit(c);
    }

    private static boolean lineEnd(char c) {
        return c == '\n' || c == '\r' || c == '\u0085' || (c | 1) == '\u2029';
    }

    /** ^ and $ in all their kinds */
    private boolean line(int op, int pos) {
        final char[] t = text;
        final int n = length;
        switch(op) {
            case Pattern.LINE_BEGIN:
                // Not behind the last line end, and not between \r and \n
                if(pos == n) return false;
                return pos == 0 || lineEnd(t[pos - 1]) && !(t[pos - 1] == '\r' && t[pos] == '\n');
            case Pattern.LINE_BEGIN_UNIX:
                return pos != n && (pos == 0 || t[pos - 1] == '\n');
            case Pattern.LINE_END_UNIX:
                return pos == n || t[pos] == '\n';
            case Pattern.LAST_NEWLINE:
                return pos == n || pos == n - 1 && t[pos] == '\n';
            case Pattern.LAST_LINE_END:
                if(pos < n - 2 || pos == n - 2 && !(t[pos] == '\r' && t[pos + 1] == '\n')) return false;
        }
        if(pos == n) return true;
        char c = t[pos];
        return lineEnd(c) && !(c == '\n' && pos > 0 && t[pos - 1] == '\r');
    }

    /* ----- replacing ----- */

    public Matcher appendReplacement(StringBuffer sb, String replacement) {
        check();
        // First the new text: when it is not correct, sb stays as it is
        String s = replacement;
        if(s.indexOf('$') >= 0 || s.indexOf('\\') >= 0) {
            StringBuffer b = new StringBuffer();
            int n = s.length(), i = 0;
            while(i < n) {
                char c = s.charAt(i++);
                if(c == '\\') {
                    if(i == n) throw new IllegalArgumentException("character to be escaped is missing");
                    b.append(s.charAt(i++));
                } else if(c == '$') {
                    if(i == n) throw new IllegalArgumentException("Illegal group reference: group index is missing");
                    int group = s.charAt(i++) - '0';
                    if(group < 0 || group > 9) throw new IllegalArgumentException("Illegal group reference");
                    // More digits as long as there is such a group
                    while(i < n) {
                        int d = s.charAt(i) - '0';
                        if(d < 0 || d > 9 || group * 10 + d > groupCount()) break;
                        group = group * 10 + d;
                        i++;
                    }
                    String text = group(group);
                    if(text != null) b.append(text);
                } else {
                    b.append(c);
                }
            }
            s = b.toString();
        }
        sb.append(input.substring(appended, groups[0])).append(s);
        appended = groups[1];
        return this;
    }

    public StringBuffer appendTail(StringBuffer sb) {
        return sb.append(input.substring(appended));
    }

    public String replaceAll(String replacement) {
        return replace(replacement, true);
    }

    public String replaceFirst(String replacement) {
        return replace(replacement, false);
    }

    private String replace(String replacement, boolean all) {
        reset();
        if(!find()) return input;
        StringBuffer sb = new StringBuffer();
        do {
            appendReplacement(sb, replacement);
        } while(all && find());
        return appendTail(sb).toString();
    }
}
