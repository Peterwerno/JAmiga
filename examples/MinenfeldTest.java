/*
 * MinenfeldTest.java - JAmiga example: JUnit 3.8.1 tests of Minenfeld
 *
 * java -cp examples.jar,junit-3.8.1.jar junit.textui.TestRunner MinenfeldTest
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

import java.util.Random;
import junit.framework.TestCase;

public class MinenfeldTest extends TestCase {
    public MinenfeldTest(String name) { super(name); }

    // 4 x 4 with one mine in the bottom right corner
    private Minenfeld corner() {
        Minenfeld f = new Minenfeld(4, 4, 1);
        f.layMine(15);
        f.laid = true;
        return f;
    }

    public void testFirstClickIsSafe() {
        for (int first = 0; first < 81; first += 8) {
            Minenfeld f = new Minenfeld(9, 9, 10);
            f.lay(first, new Random(first));
            int n = 0;
            for (int i = 0; i < 81; i++) if (f.mine[i]) n++;
            assertEquals(10, n);
            assertEquals(0, f.count[first]);
            f.openCell(first);
            assertTrue(f.changes >= 4);
            assertTrue(f.state != Minenfeld.VERLOREN);
        }
    }

    public void testNeighbourCount() {
        Minenfeld f = corner();
        assertEquals(1, f.count[10]);
        assertEquals(1, f.count[11]);
        assertEquals(1, f.count[14]);
        assertEquals(0, f.count[12]);   // the next row's left cell is no neighbour
        assertEquals(0, f.count[9]);
    }

    public void testOpenAreaWins() {
        Minenfeld f = corner();
        f.openCell(0);
        assertEquals(Minenfeld.GEWONNEN, f.state);
        assertTrue(f.flag[15]);
        assertEquals(16, f.changes);    // 15 cells and the flag
    }

    public void testMineLoses() {
        Minenfeld f = corner();
        f.toggleFlag(3);
        f.openCell(15);
        assertEquals(Minenfeld.VERLOREN, f.state);
        assertEquals(15, f.exploded);
        assertEquals(2, f.changes);     // the mine and the wrong flag
        f.openCell(0);
        assertFalse(f.open[0]);
    }

    public void testFlagProtects() {
        Minenfeld f = corner();
        f.toggleFlag(15);
        f.openCell(15);
        assertEquals(Minenfeld.LAEUFT, f.state);
        assertEquals(1, f.flags);
        f.toggleFlag(15);
        assertEquals(0, f.flags);
    }

    public void testOpenAround() {
        Minenfeld f = corner();
        f.openCell(10);
        f.openAround(10);               // no flag yet
        assertEquals(0, f.changes);
        f.toggleFlag(15);
        f.openAround(10);
        assertEquals(Minenfeld.GEWONNEN, f.state);

        f = corner();
        f.openCell(10);
        f.toggleFlag(14);               // wrong flag
        f.openAround(10);
        assertEquals(Minenfeld.VERLOREN, f.state);
    }
}
