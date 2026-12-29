import java.util.ArrayList;
import java.util.List;

/**
 * Zeigt, wie eine Exception sagt, wo der Fehler ist: Datei und Zeile jedes
 * Aufrufs. Mit "java -ea" werden auch die Zusicherungen (assert) geprueft.
 */
public class Fehlersuche {
    static int teile(int a, int b) {
        return a / b;
    }

    static int durchschnitt(List zahlen) {
        int summe = 0;
        for (int i = 0; i < zahlen.size(); i++) summe += ((Integer) zahlen.get(i)).intValue();
        return teile(summe, zahlen.size());
    }

    static int wurzel(int x) {
        assert x >= 0 : "negative Zahl: " + x;
        return (int) Math.sqrt(x);
    }

    public static void main(String[] args) {
        System.out.println("1. Durchschnitt einer leeren Liste:");
        try {
            durchschnitt(new ArrayList());
        }
        catch (ArithmeticException e) {
            e.printStackTrace(System.out);
        }

        System.out.println("2. Fehler in der Klassenbibliothek:");
        try {
            Integer.parseInt("zwoelf");
        }
        catch (NumberFormatException e) {
            e.printStackTrace(System.out);
        }

        System.out.println("3. Wurzel aus -4, mit assert:");
        try {
            System.out.println("   ergibt " + wurzel(-4) + " (assert ist aus, mit java -ea ist es an)");
        }
        catch (AssertionError e) {
            e.printStackTrace(System.out);
        }

        System.out.println("4. Eine Exception, die niemand abfaengt:");
        throw new IllegalStateException("Ende");
    }
}
