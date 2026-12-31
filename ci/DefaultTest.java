import java.lang.reflect.Method;

/**
 * What class files newer than Java 1.4 need from the VM: constants that are
 * classes, and default, static and super calls of methods in interfaces. Must print
 * the same as with the JDK, except "DefaultTest lambda", which shows that a class with
 * lambdas can be loaded and what happens when the first one is reached.
 *
 * Compile with -source 1.8 -target 1.8. No string is joined with +, as
 * that needs java.lang.StringBuilder.
 *
 * @author Peter Werno &lt;pwerno@gmx.de&gt;
 */
public class DefaultTest {
	static int inits = 0;

	static int init(String name) {
		say("  init of", name);
		return ++inits;
	}

	static void say(String what, Object value) {
		System.out.print(what);
		System.out.print(' ');
		System.out.println(value);
	}

	static void say(String what, long value) {
		say(what, String.valueOf(value));
	}

	interface Shape {
		int area();
		default int twice() { return 2 * area(); }
		default long sum(int a, long b, double c) { return a + b + (long)c + area(); }
		default String name() { return "Shape"; }
		static int unit() { return 7; }
	}

	interface Named extends Shape {
		default String name() { return "Named"; }
	}

	interface Bold extends Named {
		default String name() { return Named.super.name().concat("Bold"); }
	}

	static class Square implements Shape {
		int a;
		Square(int a) { this.a = a; }
		public int area() { return a * a; }
	}

	/* The more special interface counts, in whatever order they come */
	static class First extends Square implements Shape, Named { First() { super(2); } }
	static class Second extends First implements Shape { }
	static class Third extends Square implements Bold, Shape, Named { Third() { super(3); } }

	/* A method of a class counts more than one of an interface */
	static class Base { public String name() { return "Base"; } }
	static class FromBase extends Base implements Bold { public int area() { return 1; } }

	static class Super extends Third {
		public String name() { return super.name().concat("Super"); }
		public int twice() { return super.twice() + 1; }
	}

	/* An abstract class that leaves everything to its subclasses */
	static abstract class Open implements Named {
		int both() { return twice() + area(); }
	}
	static class Closed extends Open { public int area() { return 10; } }

	/* An interface makes a default method abstract again */
	interface Again extends Shape { int twice(); }
	static class Whole extends Square implements Again {
		Whole() { super(5); }
		public int twice() { return -1; }
	}

	interface WithInit { int N = init("WithInit"); default void nothing() { } }
	interface Plain { int N = init("Plain"); void other(); }
	interface Below extends WithInit { int N = init("Below"); }
	static class Inits implements Plain, Below {
		static int own = init("Inits");
		public void other() { }
	}

	static class Lazy { static int n = init("Lazy"); }

	static String calls(Shape s) {
		String r = s.name();
		return r.concat(" ").concat(String.valueOf(s.twice())).concat(" ").concat(String.valueOf(s.sum(1, 1L << 33, 2.5)));
	}

	static int hot(Shape[] all, int rounds) {
		int n = 0;
		for(int i = 0; i < rounds; i++) {
			Shape s = all[i % all.length];
			n += s.twice() + s.name().length() + Shape.unit();
			if(i % 3 == 0) n += (int)s.sum(i, 1, 1.0);
			if(Lazy.class == (Object)s.getClass()) n++;
		}
		return n;
	}

	static int hotClass(Third t, int rounds) {
		int n = 0;
		for(int i = 0; i < rounds; i++) n += t.twice() + t.name().length();
		return n;
	}

	static int rare(int i) {
		if(i < 0) {
			Runnable r = () -> say("lambda", "ran");
			r.run();
		}
		return i & 3;
	}

	public static void main(String[] args) throws Exception {
		if(args.length > 0) {
			int n = 0;
			for(int i = 0; i < 1000; i++) n += rare(i);
			say("without the lambda", n);
			try {
				rare(-1);
			}
			catch(LinkageError e) {
				System.out.println(e);
			}
			return;
		}

		Shape[] all = { new Square(4), new First(), new Second(), new Third(), new FromBase(), new Super(),
		                new Closed(), new Whole() };
		for(int i = 0; i < all.length; i++) say(all[i].getClass().getName(), calls(all[i]));
		say("static", Shape.unit());
		say("by class", new Third().name());
		say("abstract class", new Closed().both());
		say("Object", ((Object)all[1]).equals(all[1]) ? "same" : "other");

		say("class", DefaultTest.class);
		say("array", int[][].class);
		say("array", Shape[].class);
		say("interface", Shape.class.isInterface() ? "yes" : "no");
		say("not initialized by its constant", Lazy.class.getName());
		say("but by its field", Lazy.n);

		new Inits();
		say("initialized", inits);
		say("field", Plain.N);

		Method m = Shape.class.getMethod("name", new Class[0]);
		for(int i = 0; i < all.length; i++) say("reflection", m.invoke(all[i], new Object[0]));

		say("often", hot(all, 9000));
		say("often one class", hotClass(new Third(), 5000));
		say("often two classes", hotClass(new Super(), 5000));
	}
}
