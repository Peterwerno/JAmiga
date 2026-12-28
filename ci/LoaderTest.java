import java.io.*;
import java.net.*;
import java.util.*;

/**
 * Classes that are not on the class path but come from the class loaders of
 * a program, as plug-ins do. Prints the same as with the JDK.
 * Usage: LoaderTest <JAR of LoaderPlugin> (made by ci/loader-test.sh)
 * Peter Werno <pwerno@gmx.de>
 */
public class LoaderTest {
    /** Looks into its own JAR first, not into the parent's */
    static class Own extends URLClassLoader {
        final String name;
        Own(String name, URL jar) {
            super(new URL[] { jar }, LoaderTest.class.getClassLoader());
            this.name = name;
        }
        protected Class loadClass(String n, boolean resolve) throws ClassNotFoundException {
            if(n.startsWith("plug.")) {
                Class c = findLoadedClass(n);
                return c != null ? c : findClass(n);
            }
            if(n.equals("missing.Fails")) throw new IllegalStateException("asked for " + n);
            return super.loadClass(n, resolve);
        }
        public String toString() { return name; }
    }

    static String owner(Class c) {
        ClassLoader l = c.getClassLoader();
        return l == null ? "null" : l instanceof Own ? l.toString() : l == ClassLoader.getSystemClassLoader() ? "system" : l instanceof URLClassLoader ? "url" : "?";
    }

    public static void main(String[] args) throws Exception {
        URL jar = new File(args[0]).toURL();
        // More than one class: the others are found by the loader of the first
        Object p = new URLClassLoader(new URL[] { jar }).loadClass("plug.Main").newInstance();
        System.out.println(p + " from " + owner(p.getClass()));
        run(p);
        // Two loaders, two classes of the same name
        Object a = new Own("one", jar).loadClass("plug.Main").newInstance();
        Object b = new Own("two", jar).loadClass("plug.Main").newInstance();
        System.out.println("two classes: " + (a.getClass() != b.getClass()) + ", " + a.getClass().getName().equals(b.getClass().getName()));
        System.out.println("isInstance: " + a.getClass().isInstance(b) + " " + a.getClass().isInstance(a));
        run(a);
        run(b);
        // Nothing of this is known elsewhere
        try {
            Class.forName("plug.Main");
            System.out.println("plug.Main is known");
        } catch(ClassNotFoundException e) {
            System.out.println("plug.Main: " + e.getClass().getName());
        }
    }

    static void run(Object p) throws Exception {
        ((Runnable)p).run();
        Class c = p.getClass();
        System.out.println("array: " + c.getMethod("helpers", null).getReturnType().getComponentType().getName()
            + " " + owner(c.getMethod("helpers", null).getReturnType()));
        Object[] helpers = (Object[])c.getMethod("helpers", null).invoke(p, null);
        System.out.println("helpers: " + helpers.length + " " + owner(helpers.getClass()) + " " + helpers.getClass().getName());
        Class help = c.getMethod("take", new Class[] { helpers[0].getClass() }).getParameterTypes()[0];
        System.out.println("same class: " + (help == helpers[0].getClass()) + " " + (c.getField("helper").getType() == help));
    }
}
