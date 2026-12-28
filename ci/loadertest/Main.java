package plug;

import java.util.*;

/** The plug-in of ci/LoaderTest.java. Peter Werno <pwerno@gmx.de> */
public class Main extends Base implements Runnable, Named {
    public Helper helper;
    static int count = 0;

    static class Missed extends RuntimeException { }

    public String name() { return "main"; }

    public String toString() { return "Main(" + describe(this) + ")"; }

    public Helper[] helpers() { return new Helper[] { new Helper(1), new Helper(2) }; }

    public void take(Helper h) { helper = h; }

    public void run() {
        count++;
        System.out.println("count " + count);
        // Classes, interfaces, arrays, exceptions, class literals of its own
        take(new Helper(3));
        Named[] names = { this, helper };
        Helper[][] grid = new Helper[2][3];
        grid[1][2] = helper;
        Object o = grid;
        System.out.println(names.length + " " + names[1].name() + " " + (o instanceof Helper[][]) + " " + (o instanceof Object[]) + " " + (o instanceof Named[][]));
        System.out.println(((Named[][])o)[1][2].name() + " " + Helper.class.getName());
        try {
            helper.fail();
        } catch(Missed e) {
            System.out.println("wrong");
        } catch(Failure e) {
            System.out.println("Failure: " + e.getMessage());
        }
        try {
            Object[] objects = new Helper[1];
            // (a plain store is not checked by JAmiga)
            System.arraycopy(new Object[] { "text" }, 0, objects, 0, 1);
            System.out.println("wrong");
        } catch(ArrayStoreException e) {
            System.out.println("ArrayStoreException");
        }
        try {
            System.out.println(Class.forName("plug.Late").newInstance());
            System.out.println(Class.forName("[Lplug.Helper;", false, getClass().getClassLoader()) == Helper[].class);
        } catch(Exception e) {
            System.out.println("wrong: " + e);
        }
        // Hot code goes through the JIT
        int sum = 0;
        for(int i = 0; i < 2000; i++) sum += helper.add(i) + Helper.twice(i);
        System.out.println("sum " + sum + " " + helper.total);
        // loadertest leaves these out of the JAR
        try {
            new Gone().use();
            System.out.println("wrong");
        } catch(NoClassDefFoundError e) {
            System.out.println("NoClassDefFoundError " + (e.getMessage().indexOf("plug/Gone") >= 0));
        }
        try {
            new Orphan();
            System.out.println("wrong");
        } catch(NoClassDefFoundError e) {
            System.out.println("NoClassDefFoundError " + (e.getMessage().indexOf("plug/Gone") >= 0));
        }
    }
}

interface Named { String name(); }

class Base {
    static String describe(Named n) { return n.name() + " of Base"; }
}

class Failure extends Exception {
    Failure(String s) { super(s); }
}

class Late {
    public String toString() { return "Late"; }
}

class Gone {
    void use() { }
}

class Orphan extends Gone { }
