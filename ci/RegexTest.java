/*
 * File:    ci/RegexTest.java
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

import java.util.regex.Matcher;
import java.util.regex.Pattern;
import java.util.regex.PatternSyntaxException;

/**
 * Tests java.util.regex (classpath/java/util/regex). Prints the same as with
 * JDK 8.
 *
 * Usage: java RegexTest             the test
 *        java RegexTest time 200    how long some common things take
 */
public class RegexTest {

    /** Expressions, each with texts for it. (?...) at the beginning sets flags. */
    private static final String[][] FIND = {
        // characters, sets
        { "abc", "abc", "xabcabc", "ab", "" },
        { "\\Qa.b*\\E+", "a.b***", "axb" },
        { "\\Q1\\E\\Q.\\E2", "1.2", "1x2" },
        { "\\x41\\u0042\\0103\\t\\e", "ABC\t\33" },
        { "[a-c]+", "xxabcabd" },
        { "[^a-c]+", "xxabcabd" },
        { "[a-z&&[^bc]]+", "abcd efg" },
        { "[a-z&&[def]]+", "abcdefgh" },
        { "[a-z&&m-p]+", "klmnopq" },
        { "[a-c[x-z]0]+", "abxy0 q" },
        { "[]a]+", "]a]" },
        { "[-a]+[a-]+[\\]\\-]", "a-a-]" },
        { "[\\w.\\-]+@[\\w.\\-]+", "write to peter.x@example-host.org now" },
        { "\\d+|\\D+", "12ab34" },
        { "\\s+|\\S+", "ab \t c" },
        { "\\W+", "a, b; c" },
        { "[\\d\\s]+", "1 2 a3" },
        { "[^\\w]+", "a+-b" },
        { "\\p{Lu}\\p{Ll}+", "Hallo Welt \u00c4rger" },
        { "\\p{L}+", "gr\u00fc\u00dfe \u03b1\u03b2 12" },
        { "\\P{L}+", "a12b" },
        { "\\pL\\pN", "a1" },
        { "\\p{Upper}\\p{Lower}\\p{Digit}\\p{Punct}\\p{Space}\\p{XDigit}", "Ab1! F" },
        { "[\\p{Alpha}&&[^x]]+", "abxcd" },
        { "\\p{InGreek}+|\\p{InBasicLatin}+", "ab\u03b1\u03b2" },
        { "[\u03b1-\u03c9]+", "ab\u03b1\u03b2\u03c9" },
        { ".+", "ab\ncd\r\nef\u0085gh\u2028ij" },
        { "(?s).+", "ab\ncd" },
        { "(?d).+", "ab\rcd\nef" },
        // quantifiers
        { "a*", "aab", "" },
        { "a+?b", "aaab" },
        { "a??b", "ab" },
        { "a{2}", "aaaaa" },
        { "a{2,3}", "aaaaa" },
        { "a{2,}", "aaaaa b a" },
        { "a{2,3}?", "aaaaa" },
        { "a*+a", "aaa" },
        { "a*+b", "aaab" },
        { "a?+a", "a", "aa" },
        { "abc{2}", "abcc", "abcabc" },
        { "(?:ab){2,3}", "ababababab" },
        { "(ab)*c", "ababc", "c" },
        { "(ab)+?", "abab" },
        { "(a|ab)(c|bcd)(d*)", "abcd" },
        { "(a|b)*c", "abbac" },
        { "(a*)*b", "aaab", "b", "aac" },
        { "(a+)+b", "aaab" },
        { "(?:a|ab){2,3}?c", "abaabc" },
        { "((a)|(b))+", "ab", "ba" },
        { "(?:a|ab)*+c", "abc" },
        { "x(.*?)y(.*)y", "x1y2y3y4" },
        { ".*foo", "a foo b foo c" },
        { "<.+?>", "<b>text</b>" },
        { "\"([^\"\\\\]|\\\\.)*\"", "say \"a \\\"b\\\" c\" and \"d\"" },
        // places
        { "^a|b$", "aab\nab", "ab\n", "b\r\n" },
        { "(?m)^.*$", "ab\ncd\n\nef\r\ngh\r" },
        { "(?m)^\\s*#.*$", "a\n # b\nc # d\n#e" },
        { "(?md)^.+$", "a\rb\nc" },
        { "\\Aa|b\\z", "aab\n", "ab" },
        { "b\\Z", "ab\n", "ab\n\n" },
        { "\\bfoo\\b", "foo food foo-bar _foo" },
        { "\\Boo\\B", "food foo" },
        { "\\b", "ab cd" },
        { "\\Ga", "aaba" },
        // groups
        { "(a)(b)?(c)", "ac abc" },
        { "(\\w)\\1", "hello book" },
        { "(?i)(\\w)\\1", "Aa bB" },
        { "(a)(b)(c)(d)(e)(f)(g)(h)(i)(j)\\10\\11", "abcdefghija1ja1", "abcdefghijja1" },
        { "(?=a)\\w+", "ba ab" },
        { "\\w+(?=;)", "ab cd; ef;" },
        { "\\b(?!un)\\w+", "undo redo" },
        { "(?<=\\$)\\d+", "$12 13 $4" },
        { "(?<!\\$)\\b\\d+", "$12 13 $4" },
        { "(?<=ab?)c", "ac abc bc" },
        { "(?<=(a|bc))d", "ad bcd cd" },
        { "(?>a+)b", "aaab" },
        { "(?>a+)ab", "aaab" },
        { "(?>a|ab)c", "abc ac" },
        // flags
        { "(?i)hallo", "Hallo HALLO hallo" },
        { "(?i)[a-c]+x", "ABCx" },
        { "(?iu)\u00c4RGER", "\u00e4rger" },
        { "(?i)\u00c4rger", "\u00e4rger", "\u00c4RGER" },
        { "a(?i)b|c", "aB C c" },
        { "a(?i:b)c", "aBc aBC" },
        { "(a(?i)b)c", "aBc aBC" },
        { "(?i)a(?-i)b", "Ab AB" },
        { "(?x) a b # comment\n c [ d ]", "abcd" },
        // alternatives
        { "one|two|three|", "two three four" },
        { "|a", "a" },
        { "(|a)b", "ab" },
        { "(if|else|while|for)\\b", "for each while whilex if" },
        { "(\\d+)-(\\d+)|(\\w+)", "12-34 ab" },
        { "([+-]?\\d+(\\.\\d*)?|\\.\\d+)([eE][+-]?\\d+)?", "1.5e-10 -.5 3 +4.E2" },
        { "(\\w+)://([^/:]+)(:\\d*)?([^# ]*)", "see http://www.jamiga.de:80/index.html#top" },
        { "a{2}{3}", "aaaaaaa" },
        { "", "ab" },
    };

    private static final String[] WRONG = {
        "*a", "a**", "(a", "a)", "[a", "[b-a]", "a{", "a{2", "a{3,2}", "a{x}", "(?z)", "(?$a)", "\\p{Foo}", "\\p{",
        "\\p{}", "\\xg", "\\u12", "\\08", "\\y", "[\\b]", "[]", "[^]", "+", "(*)", "a|*", "(?i", "(?:a", "a++*", "a{,3}"
    };

    /** Text, expression, replacement */
    private static final String[][] REPLACE = {
        { "aabfooaab", "a*b", "-" },
        { "one two three", "(\\w+) (\\w+)", "$2 $1" },
        { "abc", "(b)(x)?", "[$1$2$0]" },
        { "a.b.c", "\\.", "\\\\" },
        { "10 20", "(\\d)\\d", "\\$$10" },
        { "Tab\tund  Leerzeichen ", "\\s+", " " },
        { "abc", "x*", "-" },
        { "abc", "b", "$2" },
        { "abc", "b", "$x" },
    };

    private static final String[][] SPLIT = {
        { "boo:and:foo", ":", "0", "2", "5", "-2" },
        { "boo:and:foo", "o", "0", "2", "5", "-2" },
        { ",a,,b,,", ",", "0", "3", "-1" },
        { "a1b22c", "\\d+", "0" },
        { "a , b ,c", "\\s*,\\s*", "0" },
        { "nothing", ",", "0" },
        { "", ",", "0" },
        { ",,,", ",", "0" },
    };

    public static void main(String[] args) {
        if(args.length > 1) {
            time(Integer.parseInt(args[1]));
            return;
        }
        for(int i = 0; i < FIND.length; i++) {
            for(int k = 1; k < FIND[i].length; k++) find(FIND[i][0], FIND[i][k]);
        }
        for(int i = 0; i < WRONG.length; i++) {
            try {
                Pattern.compile(WRONG[i]);
                System.out.println("wrong " + WRONG[i] + ": accepted");
            } catch(PatternSyntaxException e) {
                System.out.println("wrong " + WRONG[i] + ": " + e.getDescription() + ", " + e.getIndex() + ", " + e.getPattern());
            }
        }
        for(int i = 0; i < REPLACE.length; i++) {
            String[] r = REPLACE[i];
            String result;
            try {
                result = r[0].replaceAll(r[1], r[2]) + " | " + r[0].replaceFirst(r[1], r[2]);
            } catch(IndexOutOfBoundsException e) {
                result = "IndexOutOfBoundsException";
            } catch(IllegalArgumentException e) {
                result = "IllegalArgumentException";
            }
            System.out.println("replace " + show(r[0]) + " " + r[1] + " " + r[2] + ": " + show(result));
        }
        for(int i = 0; i < SPLIT.length; i++) {
            String[] r = SPLIT[i];
            for(int k = 2; k < r.length; k++) {
                String[] parts = r[0].split(r[1], Integer.parseInt(r[k]));
                StringBuffer b = new StringBuffer("split " + r[0] + " " + r[1] + " " + r[k] + ":");
                for(int j = 0; j < parts.length; j++) b.append(" [").append(parts[j]).append(']');
                System.out.println(b);
            }
        }
        others();
        System.out.println("DONE");
    }

    private static void find(String regex, String text) {
        StringBuffer b = new StringBuffer(show(regex) + "  " + show(text) + ":");
        Matcher m = Pattern.compile(regex).matcher(text);
        while(m.find()) groups(b, m);
        b.append(" | ").append(m.reset().lookingAt());
        if(m.reset().matches()) groups(b.append(" |"), m);
        System.out.println(b);
    }

    private static void groups(StringBuffer b, Matcher m) {
        b.append(" (").append(m.start()).append('-').append(m.end());
        for(int i = 1; i <= m.groupCount(); i++) {
            b.append(' ').append(m.start(i) < 0 ? "none" : show(m.group(i)));
        }
        b.append(')');
    }

    private static void others() {
        // A long text: no recursion, so no overflow of the stack
        StringBuffer b = new StringBuffer();
        for(int i = 0; i < 2000; i++) b.append("ab ");
        System.out.println("long " + b.toString().matches("(\\w+\\s)*") + " " + b.toString().replaceAll("(a|b)+ ", "").length());

        Matcher m = Pattern.compile("(\\d+)").matcher("a1b22c333");
        StringBuffer sb = new StringBuffer();
        while(m.find()) m.appendReplacement(sb, "<" + Integer.parseInt(m.group(1)) * 2 + ">");
        System.out.println("append " + m.appendTail(sb));
        System.out.println("find " + m.find(4) + " " + m.group() + " " + m.find() + " " + m.group() + " " + m.find());
        try {
            m.group();
            System.out.println("group without a match");
        } catch(IllegalStateException e) {
            System.out.println("IllegalStateException");
        }
        m.reset(new StringBuffer("x7"));
        System.out.println("reset " + m.find() + " " + m.start(1) + " " + m.end(1) + " " + m.groupCount());
        try {
            m.group(2);
            System.out.println("group 2");
        } catch(IndexOutOfBoundsException e) {
            System.out.println("IndexOutOfBoundsException");
        }
        Pattern p = Pattern.compile("a.B", Pattern.CASE_INSENSITIVE | Pattern.DOTALL);
        System.out.println("pattern " + p.pattern() + " " + p.flags() + " " + p.matcher("A\nb").matches() + " " + Pattern.matches("a+", "aaa"));
    }

    private static String show(String s) {
        StringBuffer b = new StringBuffer();
        for(int i = 0; i < s.length(); i++) {
            char c = s.charAt(i);
            if(c < ' ' || c > '~') b.append('{').append((int)c).append('}');
            else b.append(c);
        }
        return b.toString();
    }

    /* ----- times ----- */

    private static void time(int n) {
        long t = System.currentTimeMillis();
        "a".matches("a");
        t = lap("first use", 1, t);
        for(int i = 0; i < n; i++) Pattern.compile("(\\w+)\\s*=\\s*([^;]*);?");
        t = lap("compile", n, t);
        for(int i = 0; i < n; i++) "Amiga,500,Kickstart,1.3,Motorola 68000".split(",");
        t = lap("split", n, t);
        Matcher m = Pattern.compile("(\\w+)\\s*=\\s*([^;]*);?").matcher("name = value; other = something else");
        for(int i = 0; i < n; i++) {
            m.reset();
            while(m.find()) {}
        }
        t = lap("find with groups", n, t);
        String s = "The quick brown fox jumps over the lazy dog and runs away from it.";
        Matcher w = Pattern.compile("lazy|away").matcher(s);
        for(int i = 0; i < n; i++) {
            w.reset();
            while(w.find()) {}
        }
        t = lap("search in a line", n, t);
        for(int i = 0; i < n; i++) s.replaceAll("[aeiou]", "*");
        lap("replaceAll", n, t);
    }

    private static long lap(String what, int n, long t) {
        long now = System.currentTimeMillis();
        System.out.println("time " + what + ": " + (now - t) * 1000 / n + " us");
        return System.currentTimeMillis();
    }
}
