/*
 * WebServer.java - a small web server that shows a drawer, one thread for
 * each connection (ServerSocket, Socket).
 *
 * Java 1.4 source level. Needs a TCP/IP stack (bsdsocket.library).
 *
 *   java WebServer [<drawer> [<port>]]
 *
 * Only reads files, and only below that drawer. Ctrl-C ends it, or Break
 * <number> if it was started with Run.
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

import java.io.BufferedReader;
import java.io.File;
import java.io.FileInputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.io.OutputStream;
import java.net.InetAddress;
import java.net.ServerSocket;
import java.net.Socket;
import java.net.URLDecoder;
import java.net.URLEncoder;
import java.text.DateFormat;
import java.util.Arrays;
import java.util.Date;
import java.util.StringTokenizer;

public class WebServer extends Thread {
    /** The texts in the language of the user, examples/texte */
    static final Texte T = new Texte("WebServer");
    static File root;
    static int visitors;

    final Socket socket;

    WebServer(Socket socket) {
        this.socket = socket;
    }

    public static void main(String[] args) throws IOException {
        root = new File(args.length > 0 ? args[0] : "");
        int port = args.length > 1 ? Integer.parseInt(args[1]) : 8080;
        ServerSocket server;
        try {
            server = new ServerSocket(port);
        } catch (IOException e) {
            System.out.println(T.get("error", e));
            return;
        }
        System.out.println(T.get("shows", root.getAbsolutePath()));
        System.out.println(T.get("address", "http://" + InetAddress.getLocalHost().getHostAddress() + ":" + port + "/",
                "http://127.0.0.1:" + port + "/"));
        // (the Shell sends Ctrl-C to the program in the foreground only)
        System.out.println(T.get("stopIt"));
        for (;;)
            new WebServer(server.accept()).start();
    }

    public void run() {
        try {
            socket.setSoTimeout(30000);
            answer();
        } catch (IOException e) {
            System.out.println(T.get("aborted", e));
        } finally {
            try { socket.close(); } catch (IOException e) { }
        }
    }

    void answer() throws IOException {
        BufferedReader in = new BufferedReader(new InputStreamReader(socket.getInputStream()));
        String request = in.readLine(), line;
        if (request == null) return;
        while ((line = in.readLine()) != null && line.length() > 0) ;
        System.out.println(socket.getInetAddress().getHostAddress() + "  " + request);

        StringTokenizer parts = new StringTokenizer(request);
        String method = parts.nextToken();
        String path = parts.hasMoreTokens() ? parts.nextToken() : "/";
        boolean head = method.equals("HEAD");
        if (!head && !method.equals("GET")) {
            page("405 Method Not Allowed", T.get("impossible"), T.get("onlyGet"), head);
            return;
        }
        if (path.indexOf('?') >= 0) path = path.substring(0, path.indexOf('?'));

        // Name by name, so that nothing leads out of the drawer
        File file = root;
        StringTokenizer names = new StringTokenizer(path, "/");
        while (names.hasMoreTokens()) {
            String name = URLDecoder.decode(names.nextToken(), "ISO-8859-1");
            if (name.equals(".")) continue;
            if (name.equals("..") || name.indexOf('/') >= 0 || name.indexOf(':') >= 0) file = null;
            if (file == null) break;
            file = root == file && root.getPath().length() == 0 ? new File(name) : new File(file, name);
        }
        if (file != null && file.isDirectory() || file == root) {
            if (!path.endsWith("/")) send("301 Moved Permanently", "text/html", 0, "Location: " + path + "/\r\n");
            else if (new File(file, "index.html").exists()) file(new File(file, "index.html"), head);
            else list(file, path, head);
        } else if (file != null && file.exists()) file(file, head);
        else page("404 Not Found", T.get("notFound"), text(path), head);
    }

    void send(String status, String type, long length, String more) throws IOException {
        socket.getOutputStream().write(("HTTP/1.0 " + status + "\r\nContent-Type: " + type + "\r\nContent-Length: "
                + length + "\r\n" + more + "Connection: close\r\n\r\n").getBytes("ISO-8859-1"));
    }

    void page(String status, String title, String body, boolean head) throws IOException {
        title = entities(title);
        body = entities(body);
        byte[] page = ("<html><head><title>" + title + "</title></head>\n<body><h1>" + title + "</h1>\n" + body
                + "\n<hr>" + T.get("footer") + "</body></html>\n").getBytes("ISO-8859-1");
        send(status, "text/html; charset=ISO-8859-1", page.length, "");
        if (!head) socket.getOutputStream().write(page);
    }

    /** Letters that ISO 8859-1 does not have become &#322; and so on */
    static String entities(String s) {
        StringBuffer b = new StringBuffer();
        for (int i = 0; i < s.length(); i++) {
            char c = s.charAt(i);
            if (c < 256) b.append(c);
            else b.append("&#").append((int) c).append(';');
        }
        return b.toString();
    }

    void list(File dir, String path, boolean head) throws IOException {
        int number;
        synchronized (WebServer.class) { number = ++visitors; }
        String[] names = dir.list();
        StringBuffer b = new StringBuffer("<ul>\n");
        if (names != null) {
            Arrays.sort(names);
            for (int i = 0; i < names.length; i++) {
                File f = new File(dir, names[i]);
                boolean drawer = f.isDirectory();
                b.append("<li><a href=\"").append(link(names[i])).append(drawer ? "/\">" : "\">").append(text(names[i]))
                 .append("</a>").append(drawer ? " (" + T.get("drawer") + ")" : " " + f.length() + " Bytes").append("</li>\n");
            }
        }
        b.append("</ul>\n").append(T.get("visit", "" + number, DateFormat.getDateTimeInstance().format(new Date())));
        page("200 OK", T.get("drawerTitle", text(path)), b.toString(), head);
    }

    void file(File file, boolean head) throws IOException {
        InputStream in = new FileInputStream(file);
        try {
            send("200 OK", type(file.getName().toLowerCase()), file.length(), "");
            if (head) return;
            OutputStream out = socket.getOutputStream();
            byte[] buffer = new byte[4096];
            for (int n; (n = in.read(buffer)) > 0;)
                out.write(buffer, 0, n);
        } finally {
            in.close();
        }
    }

    static String type(String name) {
        if (name.endsWith(".html") || name.endsWith(".htm")) return "text/html";
        if (name.endsWith(".gif")) return "image/gif";
        if (name.endsWith(".png")) return "image/png";
        if (name.endsWith(".jpg") || name.endsWith(".jpeg")) return "image/jpeg";
        if (name.endsWith(".txt") || name.endsWith(".java") || name.startsWith("liesmich")) return "text/plain; charset=ISO-8859-1";
        return "application/octet-stream";
    }

    static String link(String name) throws IOException {
        String s = URLEncoder.encode(name, "ISO-8859-1");
        StringBuffer b = new StringBuffer();
        for (int i = 0; i < s.length(); i++)
            if (s.charAt(i) == '+') b.append("%20");
            else b.append(s.charAt(i));
        return b.toString();
    }

    static String text(String s) {
        StringBuffer b = new StringBuffer();
        for (int i = 0; i < s.length(); i++) {
            char c = s.charAt(i);
            if (c == '<') b.append("&lt;");
            else if (c == '&') b.append("&amp;");
            else if (c == '"') b.append("&quot;");
            else b.append(c);
        }
        return b.toString();
    }
}
