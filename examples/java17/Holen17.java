import java.io.IOException;
import java.net.URI;
import java.net.http.*;
import java.time.Duration;

/** Holt eine Seite aus dem Internet: java -cp Programs Holen17 https://... */
public class Holen17 {
    public static void main(String[] args) throws Exception {
        String adresse = args.length > 0 ? args[0] : "https://jamiga.de/";
        var client = HttpClient.newBuilder()
            .followRedirects(HttpClient.Redirect.NORMAL)
            .connectTimeout(Duration.ofSeconds(30))
            .build();
        var frage = HttpRequest.newBuilder(URI.create(adresse)).timeout(Duration.ofSeconds(60)).build();
        long start = System.currentTimeMillis();
        try {
            var antwort = client.send(frage, HttpResponse.BodyHandlers.ofString());
            String text = antwort.body();
            int von = text.indexOf("<title>"), bis = text.indexOf("</title>");
            System.out.println(adresse + ": " + antwort.statusCode() + ", " + text.length() + " Zeichen, "
                + (System.currentTimeMillis() - start) + " ms");
            if (von >= 0 && bis > von) System.out.println("Titel: " + text.substring(von + 7, bis).strip());
            antwort.sslSession().ifPresent(s -> System.out.println("Verschlüsselt mit " + s.getProtocol() + ", " + s.getCipherSuite()));
        } catch (IOException e) {
            System.out.println(adresse + " ist nicht erreichbar: " + e);
        }
    }
}
