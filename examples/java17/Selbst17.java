import java.nio.file.*;
import java.util.*;
import java.util.stream.*;

/* Dieses Programm uebersetzt der Java-Compiler (ecj.jar) auf dem Amiga selbst */
public class Selbst17 {
    sealed interface Figur permits Kreis, Rechteck {}
    record Kreis(double radius) implements Figur {}
    record Rechteck(double breite, double hoehe) implements Figur {}

    static double flaeche(Figur f) {
        if (f instanceof Kreis k) return Math.PI * k.radius() * k.radius();
        if (f instanceof Rechteck r) return r.breite() * r.hoehe();
        return 0;
    }

    public static void main(String[] args) throws Exception {
        var figuren = List.of(new Kreis(1), new Rechteck(2, 3), new Kreis(0.5));
        figuren.forEach(f -> System.out.printf("%-35s %.2f%n", f, flaeche(f)));
        Path datei = Path.of("Selbst17.txt");
        Files.write(datei, figuren.stream().map(Object::toString).toList());
        System.out.println(Files.readAllLines(datei).size() + " Zeilen in " + datei + ", "
            + figuren.stream().collect(Collectors.summingDouble(Selbst17::flaeche)).intValue() + " Quadrat insgesamt");
        System.out.println("""
            Auf dem Amiga übersetzt mit Java %s.""".formatted(System.getProperty("java.version")));
    }
}
