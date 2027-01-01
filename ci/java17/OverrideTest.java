// Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).

import java.util.HashMap;
import java.util.LinkedHashMap;

/** Methods without "public", "protected" or "private" are overridden only in their own package. */
public class OverrideTest {
	static int calls;

	/* java.util.HashMap has afterNodeInsertion(), afterNodeAccess() and reinitialize() for its package */
	static class Map1 extends HashMap<String, String> {
		private void afterNodeInsertion(boolean evict) { calls++; }
		public void reinitialize() { calls++; }
		void count() { afterNodeInsertion(true); reinitialize(); }
	}

	static class Map2 extends LinkedHashMap<String, String> {
		Map2() { super(16, 0.75f, true); }
		void afterNodeInsertion(boolean evict) { calls++; }
		protected boolean removeEldestEntry(java.util.Map.Entry<String, String> eldest) { return size() > 3; }
	}

	static class Map3 extends Map2 {
		void afterNodeInsertion(boolean evict) { calls += 100; }
		void insert() { afterNodeInsertion(false); }
	}

	static void fill(HashMap<String, String> map, int rounds) {
		for(int i = 0; i < rounds; i++) map.put("key " + i % 7, "value " + i);
		System.out.println(map.size() + " entries, " + calls + " calls");
	}

	public static void main(String[] args) {
		for(int rounds = 5; rounds < 6000; rounds *= 10) {
			Map1 one = new Map1();
			Map3 three = new Map3();

			fill(new HashMap<>(), rounds);
			fill(one, rounds);
			one.clone();
			one.count();
			fill(new Map2(), rounds);
			fill(three, rounds);
			three.insert();
			((Map2)three).afterNodeInsertion(true);
			System.out.println(three + ", " + calls + " calls");
		}
	}
}
