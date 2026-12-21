/*
 * Rechner.java - a small calculator for the shell.
 *
 * Java 1.4 source level.
 *
 *   java Rechner                 interactive, one expression per line
 *   java Rechner "2*(3+4)^2"     calculates and exits
 *
 * Knows + - * / % ^, brackets, variables (x = 3), the functions sqrt sin
 * cos tan ln log exp abs round and the constants pi and e.
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

import java.io.BufferedReader;
import java.io.InputStreamReader;
import java.util.Hashtable;

public class Rechner {
    private final Hashtable variables = new Hashtable();
    private String text;
    private int pos;

    public Rechner() {
        variables.put("pi", new Double(Math.PI));
        variables.put("e", new Double(Math.E));
    }

    /** Calculates a line: an expression or an assignment "name = expression" */
    public double calculate(String line) {
        String name = null;
        int eq = line.indexOf('=');
        if (eq > 0) {
            name = line.substring(0, eq).trim();
            if (!isName(name))
                throw new IllegalArgumentException("Ungueltiger Variablenname: " + name);
            line = line.substring(eq + 1);
        }
        text = line;
        pos = 0;
        double value = sum();
        skipSpaces();
        if (pos < text.length())
            throw new IllegalArgumentException("Unerwartetes Zeichen '" + text.charAt(pos) + "' an Stelle " + (pos + 1));
        if (name != null)
            variables.put(name, new Double(value));
        variables.put("ans", new Double(value));
        return value;
    }

    private static boolean isName(String s) {
        if (s.length() == 0 || !Character.isLetter(s.charAt(0))) return false;
        for (int i = 1; i < s.length(); i++)
            if (!Character.isLetterOrDigit(s.charAt(i))) return false;
        return true;
    }

    private void skipSpaces() {
        while (pos < text.length() && text.charAt(pos) == ' ') pos++;
    }

    private boolean accept(char c) {
        skipSpaces();
        if (pos < text.length() && text.charAt(pos) == c) {
            pos++;
            return true;
        }
        return false;
    }

    // sum = product { (+|-) product }
    private double sum() {
        double v = product();
        for (;;) {
            if (accept('+')) v += product();
            else if (accept('-')) v -= product();
            else return v;
        }
    }

    // product = power { (*|/|%) power }
    private double product() {
        double v = power();
        for (;;) {
            if (accept('*')) v *= power();
            else if (accept('/')) {
                double d = power();
                if (d == 0) throw new ArithmeticException("Division durch Null");
                v /= d;
            }
            else if (accept('%')) v %= power();
            else return v;
        }
    }

    // power = unary [ ^ power ]   (right associative)
    private double power() {
        double v = unary();
        if (accept('^')) v = Math.pow(v, power());
        return v;
    }

    private double unary() {
        if (accept('-')) return -unary();
        if (accept('+')) return unary();
        return atom();
    }

    private double atom() {
        skipSpaces();
        if (accept('(')) {
            double v = sum();
            if (!accept(')')) throw new IllegalArgumentException("Klammer ')' fehlt");
            return v;
        }
        int start = pos;
        if (pos < text.length() && (Character.isDigit(text.charAt(pos)) || text.charAt(pos) == '.')) {
            while (pos < text.length() && (Character.isDigit(text.charAt(pos)) || text.charAt(pos) == '.')) pos++;
            if (pos < text.length() && (text.charAt(pos) == 'e' || text.charAt(pos) == 'E')) {
                int save = pos++;
                if (pos < text.length() && (text.charAt(pos) == '+' || text.charAt(pos) == '-')) pos++;
                if (pos < text.length() && Character.isDigit(text.charAt(pos))) {
                    while (pos < text.length() && Character.isDigit(text.charAt(pos))) pos++;
                }
                else pos = save;
            }
            return Double.parseDouble(text.substring(start, pos));
        }
        if (pos < text.length() && Character.isLetter(text.charAt(pos))) {
            while (pos < text.length() && Character.isLetterOrDigit(text.charAt(pos))) pos++;
            String name = text.substring(start, pos);
            if (accept('(')) {
                double arg = sum();
                if (!accept(')')) throw new IllegalArgumentException("Klammer ')' fehlt");
                return function(name, arg);
            }
            Double v = (Double) variables.get(name);
            if (v == null) throw new IllegalArgumentException("Unbekannte Variable: " + name);
            return v.doubleValue();
        }
        if (pos >= text.length()) throw new IllegalArgumentException("Ausdruck unvollstaendig");
        throw new IllegalArgumentException("Unerwartetes Zeichen '" + text.charAt(pos) + "' an Stelle " + (pos + 1));
    }

    private static double function(String name, double x) {
        if (name.equals("sqrt")) return Math.sqrt(x);
        if (name.equals("sin")) return Math.sin(x);
        if (name.equals("cos")) return Math.cos(x);
        if (name.equals("tan")) return Math.tan(x);
        if (name.equals("ln")) return Math.log(x);
        if (name.equals("log")) return Math.log(x) / Math.log(10);
        if (name.equals("exp")) return Math.exp(x);
        if (name.equals("abs")) return Math.abs(x);
        if (name.equals("round")) return Math.round(x);
        throw new IllegalArgumentException("Unbekannte Funktion: " + name);
    }

    /** Whole numbers without ".0" */
    public static String format(double v) {
        if (v == Math.rint(v) && Math.abs(v) < 1e15) return Long.toString((long) v);
        return Double.toString(v);
    }

    public static void main(String[] args) throws Exception {
        Rechner r = new Rechner();
        if (args.length > 0) {
            StringBuffer line = new StringBuffer();
            for (int i = 0; i < args.length; i++) line.append(args[i]).append(' ');
            System.out.println(format(r.calculate(line.toString())));
            return;
        }
        System.out.println("JAmiga Rechner - Ausdruck eingeben, leere Zeile beendet");
        System.out.println("z.B. 2*(3+4)^2   x = sqrt(2)   sin(pi/6)*x");
        BufferedReader in = new BufferedReader(new InputStreamReader(System.in));
        for (;;) {
            System.out.print("> ");
            System.out.flush();
            String line = in.readLine();
            if (line == null || line.trim().length() == 0) break;
            try {
                System.out.println("= " + format(r.calculate(line)));
            }
            catch (RuntimeException e) {
                System.out.println("Fehler: " + e.getMessage());
            }
        }
    }
}
