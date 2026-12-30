/*
 * RechnerTest.java - JUnit 3 tests for Rechner, to try JUnit on JAmiga.
 *
 * Java 1.4 source level.
 * Run: java -cp junit.jar,examples.jar junit.textui.TestRunner RechnerTest
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

import junit.framework.TestCase;

public class RechnerTest extends TestCase {
    private Rechner r;

    protected void setUp() {
        r = new Rechner();
    }

    public void testGrundrechenarten() {
        assertEquals(14.0, r.calculate("2+3*4"), 0.0);
        assertEquals(20.0, r.calculate("(2+3)*4"), 0.0);
        assertEquals(-1.5, r.calculate("3/-2"), 0.0);
        assertEquals(1.0, r.calculate("7%3"), 0.0);
    }

    public void testPotenz() {
        assertEquals(1024.0, r.calculate("2^10"), 0.0);
        assertEquals(512.0, r.calculate("2^3^2"), 0.0);
        assertEquals(98.0, r.calculate("2*(3+4)^2"), 0.0);
    }

    public void testFunktionen() {
        assertEquals(0.5, r.calculate("sin(pi/6)"), 1e-12);
        assertEquals(3.0, r.calculate("sqrt(9)"), 0.0);
        assertEquals(2.0, r.calculate("log(100)"), 1e-12);
        assertEquals(3.0, r.calculate("round(2.5)"), 0.0);
    }

    public void testVariablen() {
        r.calculate("x = 6");
        r.calculate("y = x * 7");
        assertEquals(42.0, r.calculate("y"), 0.0);
        assertEquals(43.0, r.calculate("ans + 1"), 0.0);
    }

    public void testFehler() {
        try {
            r.calculate("1/0");
            fail("Division durch Null erwartet");
        }
        catch (ArithmeticException e) {
            assertEquals(new Texte("Rechner").get("division"), e.getMessage());
        }
        try {
            r.calculate("2*(3");
            fail("Fehlende Klammer erwartet");
        }
        catch (IllegalArgumentException e) {
            // ok
        }
    }

    public void testFormat() {
        assertEquals("42", Rechner.format(42.0));
        assertEquals("0.1", Rechner.format(0.1));
        assertEquals("-2.5", Rechner.format(-2.5));
    }
}
