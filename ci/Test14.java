// Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
// What came with JAmiga 1.4 in one go: runs the tests of this folder and
// compares what they print with the JDK. "java Test14 jdk <directory>" writes
// the files of the JDK (ci/examples.sh), without arguments it compares.
import java.io.BufferedReader;
import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.io.PrintStream;
import java.lang.reflect.InvocationTargetException;
import java.util.HashSet;
import java.util.Locale;
import java.util.TimeZone;

public class Test14 {
    // class, arguments, what it is; ThreadTest counts its errors itself, and
    // the lines of ZoneTest are in ci/zones.txt (a JDK with old zones would not do)
    static final String[][] TESTS = {
        { "ArrayStoreTest", "", "ArrayStoreException, messages of exceptions" },
        { "InnerClassTest", "", "inner classes in reflection" },
        { "EncodingTest", "names", "names of the text encodings" },
        { "EncodingTest", "xml", "XML in many encodings" },
        { "EncodingTest", "all 3 60", "tables of the text encodings (a part)" },
        { "UrlTest", "", "ftp: and mailto: addresses" },
        { "ZoneTest", "short", "time zones" },
        { "ZoneTest", "all 0 40", "time zones since 1900 (a part)" },
        { "ThreadTest", "", "threads: stop, suspend, priorities" },
    };

    static String run(final String[] test) throws Exception {
        PrintStream old = System.out;
        ByteArrayOutputStream text = new ByteArrayOutputStream();
        final String[] args = test[1].length() == 0 ? new String[0] : test[1].split(" ");
        System.setOut(new PrintStream(text, true));
        // (ThreadTest stops its thread at the end)
        Thread t = new Thread(test[0]) {
            public void run() {
                try {
                    Class.forName(test[0]).getMethod("main", new Class[] { String[].class }).invoke(null, new Object[] { args });
                } catch (InvocationTargetException e) {
                    if (!(e.getTargetException() instanceof ThreadDeath)) System.out.println(e.getTargetException());
                } catch (Exception e) {
                    System.out.println(e);
                }
            }
        };
        try {
            t.start();
            t.join();
            if (test[0].equals("ThreadTest")) Thread.sleep(1000);
        } finally {
            System.out.flush();
            System.setOut(old);
        }
        return text.toString("ISO-8859-1");
    }

    static BufferedReader reader(InputStream in) throws IOException {
        return new BufferedReader(new InputStreamReader(in, "ISO-8859-1"));
    }

    public static void main(String[] args) throws Exception {
        Locale.setDefault(Locale.ENGLISH);
        TimeZone.setDefault(TimeZone.getTimeZone("GMT"));
        if (args.length > 1) {
            for (int i = 0; i < TESTS.length; i++) {
                if (TESTS[i][0].equals("ThreadTest") || TESTS[i][0].equals("ZoneTest")) continue;
                FileOutputStream out = new FileOutputStream(args[1] + "/Test14-" + i + ".txt");
                out.write(run(TESTS[i]).getBytes("ISO-8859-1"));
                out.close();
            }
            System.exit(0);
        }
        int bad = 0;
        for (int i = 0; i < TESTS.length; i++) {
            System.out.print((i + 1) + "/" + TESTS.length + " " + TESTS[i][2] + " ... ");
            System.out.flush();
            long time = System.currentTimeMillis();
            String text = run(TESTS[i]);
            time = (System.currentTimeMillis() - time + 500) / 1000;
            BufferedReader have = reader(new ByteArrayInputStream(text.getBytes("ISO-8859-1")));
            int lines = 0, wrong = 0;
            String a, b;
            StringBuffer first = new StringBuffer();
            if (TESTS[i][0].equals("ThreadTest")) {
                boolean end = false;
                while ((a = have.readLine()) != null) {
                    if (a.equals("0 errors")) end = true;
                    else if (a.startsWith("ok") || a.equals("main has ended")) lines++;
                    else if (++wrong < 6) first.append("   " + a + "\n");
                }
                if (!end) wrong++;
            } else if (TESTS[i][0].equals("ZoneTest")) {
                HashSet good = new HashSet();
                BufferedReader want = reader(Test14.class.getResourceAsStream("zones.txt"));
                while ((a = want.readLine()) != null) good.add(a);
                // (the first line of a part has the number of its zones)
                if (TESTS[i][1].startsWith("all")) have.readLine();
                while ((a = have.readLine()) != null) {
                    lines++;
                    if (!good.contains(a) && ++wrong < 6) first.append("   " + a + "\n");
                }
                if (lines < 10) wrong++;
            } else {
                BufferedReader want = reader(Test14.class.getResourceAsStream("Test14-" + i + ".txt"));
                while (true) {
                    a = want.readLine();
                    b = have.readLine();
                    if (a == null && b == null) break;
                    lines++;
                    if (a == null || !a.equals(b)) {
                        if (++wrong < 4) first.append("   JDK:    " + a + "\n   JAmiga: " + b + "\n");
                    }
                }
                if (lines == 0) wrong++;
            }
            System.out.println((wrong == 0 ? "ok, " : wrong + " WRONG of ") + lines + " lines, " + time + " s");
            System.out.print(first);
            if (wrong != 0) bad++;
        }
        System.out.println(bad == 0 ? "ALL OK" : bad + " tests with ERRORS");
        System.exit(bad == 0 ? 0 : 10);
    }
}
