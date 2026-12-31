/*
 * Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
 * Tests annotations, generic types, records and members by reflection.
 * The output must be that of the JDK.
 */
import java.lang.annotation.*; import java.lang.reflect.*; import java.util.*; import java.util.concurrent.Callable; import java.util.function.*; import java.util.stream.*;
@ReflectionTest.Gut(wert = 7, namen = { "a", "b" }, art = ReflectionTest.Art.ZWEI, typ = String.class, inner = @ReflectionTest.Klein(3), l = 1L << 40, d = 2.5, f = 1.5f, z = true, c = 'x', by = 1, s = 2)
public class ReflectionTest<T extends Comparable<T> & java.io.Serializable> extends ArrayList<Map<String, T>> implements Supplier<List<? super T>> {
  enum Art { EINS, ZWEI { } } @Retention(RetentionPolicy.RUNTIME) @interface Klein { int value() default 5; }
  @Retention(RetentionPolicy.RUNTIME) @Inherited @interface Gut { int wert() default 1; String[] namen() default {}; Art art() default Art.EINS; Class<?> typ() default Object.class; Klein inner() default @Klein; long l() default 0; double d() default 0; float f() default 0; boolean z() default false; char c() default 'c'; byte by() default 0; short s() default 0; String ohne() default "nix"; }
  @Retention(RetentionPolicy.RUNTIME) @Target(ElementType.TYPE_USE) @interface Typ { String value(); }
  @Retention(RetentionPolicy.RUNTIME) @Repeatable(Viele.class) @interface Oft { int value(); } @Retention(RetentionPolicy.RUNTIME) @interface Viele { Oft[] value(); }
  @Klein(9) @Deprecated public Map<String, List<T[]>> feld; public static @Typ("x") List<String> stat; int nix;
  @Oft(1) @Oft(2) public <X extends Exception> T tu(@Klein(4) List<? extends T> a, int b, X... c) throws X, java.io.IOException { return null; }
  public ReflectionTest(@Klein String s) {} public List<? super T> get() { return null; }
  record Punkt(@Klein(1) int x, List<String> y, T2<Integer> z) { Punkt { if (x < 0) throw new IllegalArgumentException(); } } static class T2<Q> { }
  sealed interface Form permits Rund, Eckig {} record Rund() implements Form {} static final class Eckig implements Form {}
  static void t(String name, Callable<?> c) { try { Object o = c.call(); System.out.println(name + ": " + (o instanceof Object[] a ? Arrays.toString(a) : o)); } catch (Throwable e) { System.out.println(name + " -> " + e.toString().replaceAll("@[0-9a-f]+$", "")); if(System.getProperty("st")!=null) e.printStackTrace(System.out); } }
  static class Bean { private int zahl = 3; String text = "t"; public int getZahl() { return zahl; } public void setZahl(int z) { zahl = z; } }
  public static void main(String[] args) throws Exception {
    Class<?> c = ReflectionTest.class; Method m = Arrays.stream(c.getMethods()).filter(x -> x.getName().equals("tu")).findFirst().get();
    t("class", () -> c.toGenericString()); t("super", () -> c.getGenericSuperclass()); t("inter", () -> c.getGenericInterfaces()); t("tv", () -> c.getTypeParameters()[0].getBounds());
    t("anno", () -> c.getAnnotation(Gut.class)); t("anno2", () -> c.getAnnotation(Gut.class).equals(new Object() {}.getClass().getAnnotation(Gut.class)) + " " + c.getAnnotation(Gut.class).art() + c.getAnnotation(Gut.class).inner().value());
    t("field", () -> c.getField("feld").toGenericString()); t("fieldanno", () -> c.getField("feld").getAnnotations()); t("typeanno", () -> c.getField("stat").getAnnotatedType().getAnnotations());
    t("method", () -> m.toGenericString()); t("oft", () -> m.getAnnotationsByType(Oft.class)); t("param", () -> m.getParameterAnnotations()[0]); t("pars", () -> m.getParameters()); t("exc", () -> m.getGenericExceptionTypes()); t("genpars", () -> m.getGenericParameterTypes());
    t("ctor", () -> c.getConstructors()[0].getParameterAnnotations()[0]); t("default", () -> Gut.class.getMethod("ohne").getDefaultValue());
    t("record", () -> Punkt.class.isRecord() + " " + ReflectionTest.class.isRecord() + " " + Arrays.toString(Punkt.class.getRecordComponents())); t("rc", () -> { var r = Punkt.class.getRecordComponents(); return r[0].getAnnotation(Klein.class) + " " + r[1].getGenericType() + " " + r[2].getAccessor() + " " + r[0].getAccessor().invoke(new Punkt(4, null, null)); });
    t("sealed", () -> Form.class.isSealed() + Arrays.toString(Form.class.getPermittedSubclasses())); t("nest", () -> Rund.class.getNestHost() + " " + Arrays.stream(ReflectionTest.class.getNestMembers()).map(Class::getName).sorted().toList());
    t("enclosing", () -> { class Lokal {} Object o = new Object() {}; return Lokal.class.getEnclosingMethod() + " " + o.getClass().isAnonymousClass() + " " + Lokal.class.isLocalClass() + o.getClass().getEnclosingClass() + Lokal.class.getSimpleName() + Art.ZWEI.getDeclaringClass(); });
    t("lambdaenc", () -> { Runnable r = () -> {}; return r.getClass().isSynthetic() + " " + r.getClass().isHidden(); });
    t("private", () -> { Field f = Bean.class.getDeclaredField("zahl"); f.setAccessible(true); Bean b = new Bean(); f.setInt(b, 8); return f.get(b) + " " + Bean.class.getMethod("getZahl").invoke(b); });
    t("illegal", () -> { Field f = String.class.getDeclaredField("value"); f.setAccessible(true); return f; });
    t("invokefail", () -> Punkt.class.getDeclaredConstructors()[0].newInstance(-1, null, null)); t("wrongargs", () -> Bean.class.getMethod("setZahl", int.class).invoke(new Bean(), "x"));
    t("assert", () -> { assert args.length > 5 : "Zusicherung"; return "aus"; }); t("isanno", () -> Gut.class.isAnnotation() + " " + Gut.class.isInterface() + Modifier.toString(Gut.class.getModifiers()) + " " + Art.ZWEI.getClass().isEnum() + Arrays.toString(Art.class.getEnumConstants()));
    t("proxy", () -> { Comparator<?> p = (Comparator<?>)Proxy.newProxyInstance(ReflectionTest.class.getClassLoader(), new Class<?>[] { Comparator.class }, (q, me, a) -> me.getName().equals("compare") ? 5 : null); return ((Comparator<Object>)p).compare("a", "b") + " " + Proxy.isProxyClass(p.getClass()); });
  }
}
