/*
 * Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
 * Runs the programs of ci/java17 on an Amiga, from one JAR file: each has its
 * output of the JDK beside it (NAME.txt), which must be the same. With a
 * directory as argument it writes these files, on the JDK. -o FILE writes a
 * report, too.
 */
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.util.*;

public class Testlauf17 {
    static final String[] TESTS = { "LanguageTest", "InvokeTest", "ReflectionTest", "ObjectTest", "NumberTest", "FileTest", "ReferenceTest", "NetworkTest", "DrawTest", "PictureTest", "ColourTest", "HoldTest" };

    static final boolean GERMAN = Locale.getDefault().getLanguage().equals("de");

    static String text(String german, String english) {
        return GERMAN ? german : english;
    }

    /** What is written to the screen goes into the report as well. */
    static PrintStream report(PrintStream screen, String file) throws IOException {
        var out = new PrintStream(new FileOutputStream(file), true) {
            @Override
            public void write(byte[] b, int off, int len) {
                super.write(b, off, len);
                screen.write(b, off, len);
            }

            @Override
            public void write(int b) {
                super.write(b);
                screen.write(b);
            }
        };
        var runtime = Runtime.getRuntime();
        out.println("JAmiga " + System.getProperty("java.vm.version") + ", Java " + System.getProperty("java.version") + ", " + new Date());
        out.println(System.getProperty("os.name") + " " + System.getProperty("os.version") + ", " + System.getProperty("os.arch") + ", "
                + runtime.maxMemory() / 1024 / 1024 + " MB");
        return out;
    }

    public static void main(String[] args) throws Exception {
        PrintStream console = System.out, screen = console;
        if (args.length == 2 && args[0].equals("-o")) {
            screen = report(console, args[1]);
            args = new String[0];
        }
        int errors = 0;
        for (String test : TESTS) {
            if (test.equals("NetworkTest") && args.length == 0) try (var server = new java.net.ServerSocket(0)) {
                // (there is a TCP/IP stack)
            } catch (IOException e) {
                screen.println("NetworkTest     " + text("nicht geprüft: ", "not checked: ") + e.getMessage());
                continue;
            }
            long start = System.currentTimeMillis();
            var output = new ByteArrayOutputStream();
            System.setOut(new PrintStream(output, true, StandardCharsets.UTF_8));
            try {
                Class.forName(test).getMethod("main", String[].class).invoke(null, (Object) new String[0]);
            } catch (java.lang.reflect.InvocationTargetException e) {
                e.getCause().printStackTrace(screen);
            } finally {
                System.setOut(console);
            }
            if (args.length > 0) {
                try (var file = new FileOutputStream(new File(args[0], test + ".txt"))) {
                    output.writeTo(file);
                }
                continue;
            }
            List<String> wanted;
            try (var in = Testlauf17.class.getResourceAsStream(test + ".txt")) {
                wanted = new String(in.readAllBytes(), StandardCharsets.UTF_8).lines().toList();
            }
            List<String> got = output.toString(StandardCharsets.UTF_8).lines().toList();
            int wrong = 0;
            for (int i = 0; i < Math.max(wanted.size(), got.size()); i++) {
                String a = i < wanted.size() ? wanted.get(i) : text("(nichts)", "(nothing)"), b = i < got.size() ? got.get(i) : text("(nichts)", "(nothing)");
                if (a.equals(b)) continue;
                if (wrong++ < 5) screen.println(text("  erwartet:  ", "  expected:  ") + a + text("\n  bekommen:  ", "\n  got:       ") + b);
            }
            screen.printf(text("%-15s %3d Zeilen, %d Fehler, %d ms%n", "%-15s %3d lines, %d errors, %d ms%n"), test, wanted.size(), wrong, System.currentTimeMillis() - start);
            errors += wrong;
        }
        if (args.length == 0) screen.println(errors + text(" Fehler", " errors"));
    }
}
