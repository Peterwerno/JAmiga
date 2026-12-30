// Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
import java.lang.reflect.Modifier;
import java.util.Arrays;
import java.util.Map;

/** Reflection of inner classes; the output must be that of a JDK. */
public class InnerClassTest {
    public static class Open { public static class Deep { } }
    protected static abstract class Half { }
    static class Pack { }
    private static class Closed { }
    public class Member { private final class Deeper { } }
    public interface Face { int X = 1; class InFace { } }
    private interface Own { }
    public static class Child extends Open { public static class Mine { } }

    static String name(Class c) { return c == null ? "null" : c.getName(); }

    static String list(Class[] c) {
        String[] s = new String[c.length];
        for (int i = 0; i < s.length; i++) s[i] = name(c[i]);
        Arrays.sort(s);
        return Arrays.asList(s).toString();
    }

    static void show(Class c) {
        System.out.println(name(c) + ": " + Modifier.toString(c.getModifiers())
            + " (" + c.getModifiers() + "), in " + name(c.getDeclaringClass()));
        System.out.println("  declared " + list(c.getDeclaredClasses()));
        System.out.println("  public   " + list(c.getClasses()));
    }

    public static void main(String[] args) throws Exception {
        class Local { }
        Object anonymous = new Object() { };
        Class[] all = { InnerClassTest.class, Open.class, Open.Deep.class, Half.class,
            Pack.class, Closed.class, Member.class, Member.Deeper.class, Face.class,
            Face.InFace.class, Own.class, Child.class, Child.Mine.class, Local.class,
            anonymous.getClass(), int.class, void.class, Open[].class, int[][].class,
            Closed[].class, Runnable.class, Map.Entry.class, String.class,
            java.awt.geom.Point2D.Double.class, java.awt.geom.Point2D.class };
        for (int i = 0; i < all.length; i++) show(all[i]);
        // found through reflection only
        Class[] d = Class.forName("InnerClassTest$Member").getDeclaredClasses();
        System.out.println(d.length + " " + name(d[0].getDeclaringClass()));
    }
}
