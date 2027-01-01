import com.sun.net.httpserver.HttpServer;
import java.io.IOException;
import java.net.InetSocketAddress;
import java.nio.charset.StandardCharsets;
import java.time.LocalTime;
import java.util.concurrent.Executors;

/** Ein kleiner Webserver: java -cp Programs Webserver17 [Port], Ende mit Ctrl-C */
public class Webserver17 {
    record Seite(String titel, String text) {
        byte[] html() {
            return """
                <!DOCTYPE html>
                <html><head><title>%s</title></head>
                <body><h1>%1$s</h1><p>%s</p></body></html>
                """.formatted(titel, text).getBytes(StandardCharsets.UTF_8);
        }
    }

    public static void main(String[] args) throws IOException {
        int port = args.length > 0 ? Integer.parseInt(args[0]) : 8080;
        var server = HttpServer.create(new InetSocketAddress(port), 10);
        server.createContext("/", frage -> {
            var seite = new Seite("JAmiga mit Java " + System.getProperty("java.version"),
                "Es ist " + LocalTime.now().withNano(0) + ". Gefragt war nach " + frage.getRequestURI().getPath());
            byte[] html = seite.html();
            frage.getResponseHeaders().set("Content-Type", "text/html; charset=utf-8");
            frage.sendResponseHeaders(200, html.length);
            frage.getResponseBody().write(html);
            frage.close();
            System.out.println(frage.getRemoteAddress() + " " + frage.getRequestURI());
        });
        server.setExecutor(Executors.newFixedThreadPool(4));
        server.start();
        System.out.println("Bereit: http://localhost:" + port + "/  (Ende mit Ctrl-C)");
    }
}
