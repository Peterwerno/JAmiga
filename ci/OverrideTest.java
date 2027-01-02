// Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).

import java.util.HashMap;
import java.util.LinkedHashMap;
import java.util.Map;

/**
 * Methods without "public", "protected" or "private" are overridden only in
 * their own package. The HashMap of GNU Classpath has addEntry() and
 * putAllInternal() for java.util. The same names here are other methods, so
 * nobody but this program calls them (as with the JDK, which has no such ones).
 */
public class OverrideTest {
	static int calls;

	static class Map1 extends HashMap {
		void addEntry(Object key, Object value, int index, boolean remove) { calls++; }
		public void putAllInternal(Map map) { calls++; }
		void count() { addEntry(null, null, 0, false); putAllInternal(null); }
	}

	static class Map2 extends LinkedHashMap {
		Map2() { super(16, 0.75f, true); }
		void addEntry(Object key, Object value, int index, boolean remove) { calls++; }
		protected boolean removeEldestEntry(Map.Entry eldest) { return size() > 3; }
	}

	static class Map3 extends Map2 {
		void addEntry(Object key, Object value, int index, boolean remove) { calls += 100; }
	}

	/* A private method with the name of one of a subclass */
	static class Base {
		private int secret() { return 1; }
		int call() { return secret(); }
	}

	static class Sub extends Base {
		public int secret() { return 2; }
	}

	static void fill(HashMap map, int rounds) {
		for(int i = 0; i < rounds; i++) map.put("key " + i % 7, "value " + i);
		System.out.println(map.size() + " entries, " + calls + " calls");
	}

	public static void main(String[] args) throws Exception {
		for(int rounds = 5; rounds < 6000; rounds *= 10) {
			Map1 one = new Map1();
			Map3 three = new Map3();

			fill(new HashMap(), rounds);
			fill(one, rounds);
			System.out.println(((HashMap)one.clone()).size() + " in the copy");
			one.count();
			fill(new Map2(), rounds);
			fill(three, rounds);
			((Map2)three).addEntry(null, null, 0, false);
			System.out.println(three + ", " + calls + " calls");
		}
		java.lang.reflect.Method secret = Base.class.getDeclaredMethod("secret", new Class[0]);
		secret.setAccessible(true);
		System.out.println(new Sub().call() + " " + secret.invoke(new Sub(), new Object[0]) + " " + new Sub().secret());
	}
}
