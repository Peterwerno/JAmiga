/*
 * File:    ci/LoopTest.java
 * Project: JAmiga
 *
 * Copyright (C) 2026 Peter Werno
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, see
 * <https://www.gnu.org/licenses/>.
 *
 * Peter Werno <pwerno@gmx.de>
 *
 */

/**
 * Loops, whose local variables the JIT keeps in registers.
 *
 * check: prints results, which must be the same as with the JDK (also after
 * exceptions, calls and collections of garbage in the middle of a loop)
 * time [n]: how long each kind of loop takes
 */
public class LoopTest {
	int field;
	static int count;

	static int calcSum(int value) {
		int retVal = 0;
		for(int i = 0; i < value; i++) retVal += i;
		return retVal;
	}

	static int sieve(int n) {
		boolean[] no = new boolean[n + 1];
		int primes = 0;
		for(int i = 2; i <= n; i++) {
			if(no[i]) continue;
			primes++;
			for(int j = i + i; j <= n; j += i) no[j] = true;
		}
		return primes;
	}

	static int sort(int n) {
		int[] a = new int[n];
		int seed = 42, sum = 0;
		for(int i = 0; i < a.length; i++) {
			seed = seed * 1103515245 + 12345;
			a[i] = (seed >>> 16) & 1023;
		}
		for(int i = a.length - 1; i > 0; i--)
			for(int j = 0; j < i; j++)
				if(a[j] > a[j + 1]) {
					int t = a[j];
					a[j] = a[j + 1];
					a[j + 1] = t;
				}
		for(int i = 0; i < n; i++) sum = sum * 31 + a[i];
		return sum;
	}

	static int copy(int n) {
		byte[] from = new byte[n], to = new byte[n];
		for(int i = 0; i < n; i++) from[i] = (byte)(i * 7);
		for(int k = 0; k < 10; k++)
			for(int i = 0; i < n; i++) to[i] = (byte)(from[i] + k);
		int sum = 0;
		for(int i = 0; i < n; i++) sum += to[i];
		return sum;
	}

	static int matrix(int n) {
		int[][] a = new int[n][n], b = new int[n][n], c = new int[n][n];
		for(int i = 0; i < n; i++)
			for(int j = 0; j < n; j++) {
				a[i][j] = i + j;
				b[i][j] = i - j;
			}
		for(int i = 0; i < n; i++)
			for(int j = 0; j < n; j++) {
				int s = 0;
				for(int k = 0; k < n; k++) s += a[i][k] * b[k][j];
				c[i][j] = s;
			}
		int sum = 0;
		for(int i = 0; i < n; i++)
			for(int j = 0; j < n; j++) sum = sum * 17 + c[i][j];
		return sum;
	}

	static int hash(char[] text, int rounds) {
		int h = 0;
		for(int k = 0; k < rounds; k++)
			for(int i = 0; i < text.length; i++) h = 31 * h + text[i];
		return h;
	}

	static long longSum(int n) {
		long sum = 0;
		for(int i = 0; i < n; i++) sum += i * 1000003;
		return sum;
	}

	static int mandel(int size) {
		int sum = 0;
		for(int y = 0; y < size; y++)
			for(int x = 0; x < size; x++) {
				int cr = (x * 3 << 12) / size - (2 << 12), ci = (y * 2 << 12) / size - (1 << 12);
				int zr = 0, zi = 0, n = 0;
				while(n < 30 && (zr * zr >> 12) + (zi * zi >> 12) < 4 << 12) {
					int t = (zr * zr >> 12) - (zi * zi >> 12) + cr;
					zi = (zr * zi >> 11) + ci;
					zr = t;
					n++;
				}
				sum += n;
			}
		return sum;
	}

	int fields(int n) {
		field = 0;
		for(int i = 0; i < n; i++) field += i;
		return field;
	}

	static int other(int x) {
		if(x < 0) throw new IllegalArgumentException("x = " + x);
		int s = 0;
		for(int i = 0; i < 3; i++) s += x * i;
		count++;
		return s;
	}

	static int calls(int n) {
		int sum = 0, twice = 0;
		for(int i = 0; i < n; i++) {
			sum += other(i);
			twice += i << 1;
		}
		return sum ^ twice;
	}

	static double doubles(int n) {
		double sum = 0;
		float f = 1;
		for(int i = 1; i <= n; i++) {
			sum += 1.0 / i;
			f = f * 1.0001f + i;
		}
		return sum + f;
	}

	/* --------------------------------------------- only for check */

	/** An index out of bounds in the middle: which values do the variables have? */
	static String bounds(int[] a, int limit) {
		int i = 0, sum = 0, last = -1;
		long total = 1;
		try {
			for(i = 0; i < limit; i++) {
				last = i * 3;
				total = total * 3 + i;
				sum += a[i];
			}
		}
		catch(ArrayIndexOutOfBoundsException e) {
			return "bounds " + i + " " + sum + " " + last + " " + total;
		}
		catch(NullPointerException e) {
			return "null " + i + " " + sum + " " + last + " " + total;
		}
		return "ok " + i + " " + sum + " " + last + " " + total;
	}

	/** The exception is caught in the loop, which goes on */
	static String inside(int n) {
		int caught = 0, sum = 0, zero = 0;
		int[] a = new int[5];
		for(int i = 0; i < n; i++) {
			try {
				a[i % 7] += i;
				sum += 100 / (i % 5);
			}
			catch(ArithmeticException e) {
				zero += i;
			}
			catch(ArrayIndexOutOfBoundsException e) {
				caught += i;
			}
			finally {
				sum++;
			}
		}
		return caught + " " + sum + " " + zero + " " + a[0] + " " + a[4];
	}

	/** References that change in the loop, with much garbage */
	static int garbage(int n) {
		Object[] list = null;
		int length = 0, sum = 0;
		for(int i = 0; i < n; i++) {
			Object[] next = { list, new Integer(i), new int[200] };
			list = next;
			if(++length == 50) {
				for(Object[] l = list; l != null; l = (Object[])l[0]) sum += ((Integer)l[1]).intValue();
				list = null;
				length = 0;
			}
		}
		return sum;
	}

	/** Two arrays change places, one is null for a while */
	static String swap(int n) {
		int[] a = { 1, 2, 3 }, b = { 40, 50, 60, 70 };
		int sum = 0, nulls = 0;
		for(int i = 0; i < n; i++) {
			int[] t = a;
			a = b;
			b = t;
			if(i % 10 == 9) a = null;
			try {
				sum += a[i & 1] + a.length;
				a[2]++;
			}
			catch(NullPointerException e) {
				nulls++;
				a = new int[] { i, i, i };
			}
		}
		return sum + " " + nulls + " " + a[2] + " " + b[2];
	}

	/** More variables than registers, loops with break and continue */
	static int many(int n) {
		int a = 1, b = 2, c = 3, d = 4, e = 5, f = 6, g = 7, h = 8;
	outer:
		for(int i = 0; i < n; i++) {
			for(int j = 0; ; j++) {
				a += b ^ i; b -= c; c = c * 3 + j; d ^= a >> 3;
				if((d & 15) == 7) continue outer;
				if(j > 6) break;
				if(d == 12345) break outer;
				e = e + d; f = e - f; g += f >>> 2; h ^= g << 1;
			}
			a++;
			switch(i % 4) {
				case 0: b += h; break;
				case 1: c -= g; continue;
				case 3: d++;
			}
			h += a & b;
		}
		return a + 3 * b + 5 * c + 7 * d + 11 * e + 13 * f + 17 * g + 19 * h;
	}

	static long longs(int n) {
		long a = 1, b = -1, c = 0x123456789L;
		int k = 0;
		do {
			a = a * 31 + k;
			b ^= a >>> 7;
			c = (c << 3) - (b & 0xFFFFFFFFFL);
			if(a > b) c = -c;
			if(c == a) break;
		} while(++k < n);
		return a ^ b ^ c;
	}

	static int whileNull(Object[] chain) {
		int n = 0;
		while(chain != null) {
			chain = (Object[])chain[0];
			n++;
		}
		return n;
	}

	static void check() {
		int[] ten = new int[10];
		Object[] chain = null;
		for(int i = 0; i < 10; i++) ten[i] = i * i;
		for(int i = 0; i < 77; i++) chain = new Object[] { chain };
		// several times: first the interpreter, then native code
		for(int k = 0; k < 12; k++) {
			String s = k + ": " + calcSum(100 * k) + " " + sieve(100 * k) + " " + sort(5 * k) + " " + copy(20 * k) + " " +
			           matrix(k) + " " + hash("Ein Text mit Umlauten".toCharArray(), k) + " " + longSum(1000 * k) + " " +
			           mandel(k) + " " + new LoopTest().fields(50 * k) + " " + calls(30 * k) + " " + doubles(10 * k);
			System.out.println(s);
			System.out.println(bounds(ten, 5 + k) + ", " + bounds(null, k) + ", " + inside(10 * k) + ", " + swap(11 * k) + ", " +
			                   many(20 * k) + ", " + longs(10 * k + 1) + ", " + whileNull(chain));
		}
		System.out.println(garbage(2000));
		try {
			int s = 0;
			for(int i = 20; ; i--) s += other(i);
		}
		catch(IllegalArgumentException e) {
			System.out.println(e.getMessage() + " " + count);
		}
		System.out.println("DONE");
	}

	static void report(String name, long start, long result) {
		System.out.println("time " + name + " " + (System.currentTimeMillis() - start) + " ms (" + result + ")");
	}

	static void time(int n) {
		long t;
		int r = 0;
		calcSum(100); sieve(50); sort(20); copy(20); matrix(4); longSum(100); mandel(4); calls(20); doubles(20);
		new LoopTest().fields(100);
		char[] text = "The quick brown fox jumps over the lazy dog, and so on and on.".toCharArray();
		hash(text, 5);
		t = System.currentTimeMillis(); r = calcSum(400 * n); report("calcSum", t, r);
		t = System.currentTimeMillis(); r = sieve(80 * n); report("sieve", t, r);
		t = System.currentTimeMillis(); for(int i = 0; i < n / 50; i++) r += sort(100); report("sort", t, r);
		t = System.currentTimeMillis(); r = copy(10 * n); report("copy", t, r);
		t = System.currentTimeMillis(); for(int i = 0; i < n / 200; i++) r += matrix(20); report("matrix", t, r);
		t = System.currentTimeMillis(); r = hash(text, 2 * n); report("hash", t, r);
		t = System.currentTimeMillis(); r = (int)longSum(100 * n); report("longSum", t, r);
		t = System.currentTimeMillis(); r = mandel(32 * n / 1000); report("mandel", t, r);
		t = System.currentTimeMillis(); r = new LoopTest().fields(100 * n); report("fields", t, r);
		t = System.currentTimeMillis(); r = calls(4 * n); report("calls", t, r);
		t = System.currentTimeMillis(); r = (int)doubles(3 * n); report("doubles", t, r);
	}

	public static void main(String[] args) {
		if(args.length > 0 && args[0].equals("time")) time(args.length > 1 ? Integer.parseInt(args[1]) : 1000);
		else check();
	}
}
