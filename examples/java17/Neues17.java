import java.math.BigInteger;
import java.util.*;

/** Was Java 17 kann und Java 1.4 nicht: Generics, Records, enum, switch mit Ergebnis, Textbloecke ... */
public class Neues17 {
    record Punkt(int x, int y) {
        double abstand() { return Math.sqrt(x * x + y * y); }
    }

    enum Rechner { A500, A1200, A4000, PEGASOS }

    sealed interface Form permits Kreis, Rechteck { }
    record Kreis(double radius) implements Form { }
    record Rechteck(double breite, double hoehe) implements Form { }

    static double flaeche(Form f) {
        if (f instanceof Kreis k) return Math.PI * k.radius() * k.radius();
        if (f instanceof Rechteck r) return r.breite() * r.hoehe();
        return 0;
    }

    static String prozessor(Rechner r) {
        return switch (r) {
            case A500 -> "68000";
            case A1200 -> "68EC020";
            case A4000 -> "68040";
            case PEGASOS -> "PowerPC";
        };
    }

    public static void main(String[] args) throws Exception {
        System.out.println("Java " + System.getProperty("java.version") + " in " + System.getProperty("java.vm.name")
            + " auf " + System.getProperty("os.name"));
        System.out.println("""
            Ein Textblock:
              mit Einrueckung""");

        var liste = new ArrayList<>(List.of("Agnus", "Paula", "Denise", "Lisa", "Alice"));
        Collections.sort(liste);
        System.out.println("Sortiert: " + liste);

        Map<String, Integer> jahre = new TreeMap<>(Map.of("A1000", 1985, "A500", 1987, "A1200", 1992));
        for (var e : jahre.entrySet()) System.out.println(e.getKey() + " kam " + e.getValue());

        var p = new Punkt(3, 4);
        System.out.println("Abstand von (" + p.x() + "," + p.y() + "): " + p.abstand());
        System.out.println("Kreis: " + flaeche(new Kreis(1)) + ", Rechteck: " + flaeche(new Rechteck(2, 3.5)));
        for (var r : Rechner.values()) System.out.println(r + " hat einen " + prozessor(r));

        System.out.println("2 hoch 200 = " + BigInteger.TWO.pow(200));
        System.out.println("ha".repeat(3) + "  weg damit  ".strip() + " " + "Zeile 1\nZeile 2".indexOf("Zeile 2"));

        var t = new Thread(new Runnable() {
            public void run() { System.out.println("Hier ist " + Thread.currentThread().getName()); }
        }, "ein zweiter Thread");
        t.start();
        t.join();

        try {
            Object o = "Text";
            System.out.println((Integer) o);
        }
        catch (ClassCastException e) {
            System.out.println("Gefangen: " + e.getStackTrace()[0]);
        }
        System.out.println("Fertig.");
    }
}
