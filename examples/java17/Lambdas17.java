import java.util.*;
import java.util.concurrent.*;
import java.util.function.*;
import java.util.stream.*;

/** Lambdas, Streams und String.format mit Java 17 */
public class Lambdas17 {
    record Amiga(String name, int jahr, double mhz) { }

    static long zeit(Runnable r) {
        long start = System.nanoTime();
        r.run();
        return (System.nanoTime() - start) / 1000000;
    }

    public static void main(String[] args) throws Exception {
        var liste = List.of(new Amiga("A500", 1987, 7.09), new Amiga("A4000", 1992, 25), new Amiga("A1000", 1985, 7.09),
            new Amiga("A3000", 1990, 25), new Amiga("A1200", 1992, 14.18), new Amiga("A600", 1992, 7.09));

        liste.stream().sorted(Comparator.comparingInt(Amiga::jahr).thenComparing(Amiga::name))
            .forEach(a -> System.out.println(String.format(Locale.ROOT, "%-6s %d %6.2f MHz", a.name(), a.jahr(), a.mhz())));

        System.out.println("Nach Jahr: " + liste.stream().collect(
            Collectors.groupingBy(Amiga::jahr, TreeMap::new, Collectors.mapping(Amiga::name, Collectors.joining("+")))));
        System.out.println("Ein Record: " + liste.get(0));
        System.out.println("Quadrate: " + IntStream.rangeClosed(1, 10).map(x -> x * x).boxed().collect(Collectors.toList()));

        Function<Integer, Function<Integer, Integer>> plus = a -> b -> a + b;
        System.out.println("20 + 22 = " + plus.apply(20).apply(22));
        System.out.println("Suche: " + Pattern17.woerter("Agnus, Paula und Denise"));

        ExecutorService helfer = Executors.newFixedThreadPool(3);
        var summen = new ArrayList<Future<Integer>>();
        for (int i = 1; i <= 3; i++) {
            int n = i * 1000;
            summen.add(helfer.submit(() -> IntStream.rangeClosed(1, n).sum()));
        }
        for (var f : summen) System.out.println("Summe aus einem anderen Thread: " + f.get());
        helfer.shutdown();

        System.out.println("Datum: " + java.time.LocalDate.of(1985, 7, 23).plusYears(40).getDayOfWeek());
        System.out.println("Eine Million Zahlen im Stream: "
            + zeit(() -> IntStream.range(0, 1000000).filter(x -> x % 3 == 0).mapToLong(x -> x).sum()) + " ms");
        System.out.println("Fertig.");
    }

    static class Pattern17 {
        static List<String> woerter(String text) {
            return java.util.regex.Pattern.compile("[A-Z]\\w+").matcher(text).results().map(m -> m.group()).toList();
        }
    }
}
