/*
 * Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
 * Runs the programs of ci/java17 on an Amiga, from one JAR file: each has its
 * output of the JDK beside it (NAME.txt), which must be the same. With a
 * directory as argument it writes these files, on the JDK.
 */
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.util.*;

public class Testlauf17 {
    static final String[] TESTS = { "LanguageTest", "InvokeTest", "ReflectionTest", "ObjectTest", "NumberTest", "FileTest", "ReferenceTest", "NetworkTest", "DrawTest", "ColourTest", "HoldTest" };

    public static void main(String[] args) throws Exception {
        PrintStream screen = System.out;
        int errors = 0;
        for (String test : TESTS) {
            if (test.equals("NetworkTest") && args.length == 0) try (var server = new java.net.ServerSocket(0)) {
                // (there is a TCP/IP stack)
            } catch (IOException e) {
                screen.println("NetworkTest     nicht geprüft: " + e.getMessage());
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
                System.setOut(screen);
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
                String a = i < wanted.size() ? wanted.get(i) : "(nichts)", b = i < got.size() ? got.get(i) : "(nichts)";
                if (a.equals(b)) continue;
                if (wrong++ < 5) screen.println("  erwartet:  " + a + "\n  bekommen:  " + b);
            }
            screen.printf("%-15s %3d Zeilen, %d Fehler, %d ms%n", test, wanted.size(), wrong, System.currentTimeMillis() - start);
            errors += wrong;
        }
        if (args.length == 0) screen.println(errors + " Fehler");
    }
}
