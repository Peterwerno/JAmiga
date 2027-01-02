/* Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL). */
import java.io.*;
import java.net.*;
import java.nio.ByteBuffer;
import java.nio.channels.*;
import java.nio.charset.StandardCharsets;
import java.util.*;
import java.util.concurrent.*;

/**
 * The network with OpenJDK 17: everything goes to this computer itself
 * (127.0.0.1), so it needs a TCP/IP stack but no internet. The output is the
 * same as that of the JDK.
 */
public class NetworkTest {
    static final InetAddress HERE = InetAddress.getLoopbackAddress();

    interface Test { Object run() throws Exception; }

    static void show(String name, Test test) {
        Object result;
        try {
            result = test.run();
        } catch (Throwable e) {
            result = e;
        }
        System.out.println(name + ": " + result);
    }

    static Thread start(Test test) {
        Thread thread = new Thread(() -> {
            try {
                test.run();
            } catch (Exception e) {
                System.out.println("in the other thread: " + e);
            }
        });
        thread.start();
        return thread;
    }

    static String read(SocketChannel channel, int length) throws IOException {
        ByteBuffer buffer = ByteBuffer.allocate(length);
        while (buffer.hasRemaining() && channel.read(buffer) >= 0) ;
        return new String(buffer.array(), 0, buffer.position(), StandardCharsets.US_ASCII);
    }

    static ByteBuffer bytes(String text) { return ByteBuffer.wrap(text.getBytes(StandardCharsets.US_ASCII)); }

    public static void main(String[] args) throws Exception {
        show("localhost", () -> InetAddress.getByName("localhost").getHostAddress());
        show("address", () -> InetAddress.getByName("192.168.1.20") + " " + InetAddress.getByAddress(new byte[] { 10, 0, 0, 1 }));
        show("unknown", () -> InetAddress.getByName("nobody.invalid"));
        show("reachable", () -> HERE.isReachable(2000));
        show("loopback interface", () -> {
            NetworkInterface found = NetworkInterface.getByInetAddress(HERE);
            return found.isLoopback() + " " + found.isUp();
        });

        show("echo", () -> {
            try (ServerSocket server = new ServerSocket(0, 5, HERE)) {
                Thread t = start(() -> {
                    try (Socket s = server.accept()) {
                        BufferedReader in = new BufferedReader(new InputStreamReader(s.getInputStream()));
                        PrintWriter out = new PrintWriter(s.getOutputStream(), true);
                        for (String line; (line = in.readLine()) != null; ) out.println(line.toUpperCase(Locale.ROOT));
                    }
                    return null;
                });
                try (Socket s = new Socket(HERE, server.getLocalPort())) {
                    s.setTcpNoDelay(true);
                    PrintWriter out = new PrintWriter(s.getOutputStream(), true);
                    BufferedReader in = new BufferedReader(new InputStreamReader(s.getInputStream()));
                    out.println("one");
                    String first = in.readLine();
                    out.println("two");
                    String second = in.readLine();
                    s.shutdownOutput();
                    return first + " " + second + " " + in.readLine() + " " + s.getTcpNoDelay() + " " + s.getInetAddress()
                        + " " + (s.getPort() == server.getLocalPort());
                } finally {
                    t.join();
                }
            }
        });
        show("much data", () -> {
            byte[] data = new byte[300000];
            new Random(5).nextBytes(data);
            try (ServerSocket server = new ServerSocket(0, 5, HERE)) {
                Thread t = start(() -> {
                    try (Socket s = server.accept()) {
                        s.getOutputStream().write(data);
                    }
                    return null;
                });
                try (Socket s = new Socket(HERE, server.getLocalPort())) {
                    byte[] got = s.getInputStream().readAllBytes();
                    t.join();
                    return got.length + " " + Arrays.equals(got, data);
                }
            }
        });
        show("refused", () -> {
            int port;
            try (ServerSocket server = new ServerSocket(0, 5, HERE)) {
                port = server.getLocalPort();
            }
            return new Socket(HERE, port);
        });
        show("in use", () -> {
            try (ServerSocket server = new ServerSocket(0, 5, HERE)) {
                return new ServerSocket(server.getLocalPort(), 5, HERE);
            }
        });
        show("read timeout", () -> {
            try (ServerSocket server = new ServerSocket(0, 5, HERE); Socket s = new Socket(HERE, server.getLocalPort())) {
                s.setSoTimeout(200);
                return s.getInputStream().read();
            }
        });
        show("accept timeout", () -> {
            try (ServerSocket server = new ServerSocket(0, 5, HERE)) {
                server.setSoTimeout(200);
                return server.accept();
            }
        });
        show("closed by another thread", () -> {
            ServerSocket server = new ServerSocket(0, 5, HERE);
            start(() -> { Thread.sleep(200); server.close(); return null; });
            return server.accept();
        });
        show("socket closed while reading", () -> {
            try (ServerSocket server = new ServerSocket(0, 5, HERE)) {
                Socket s = new Socket(HERE, server.getLocalPort());
                start(() -> { Thread.sleep(200); s.close(); return null; });
                return s.getInputStream().read();
            }
        });
        show("options", () -> {
            try (Socket s = new Socket()) {
                s.setKeepAlive(true);
                s.setSoLinger(true, 7);
                s.setReuseAddress(true);
                return s.getKeepAlive() + " " + s.getSoLinger() + " " + s.getReuseAddress() + " " + (s.getSendBufferSize() > 1000) + " " + s.isConnected();
            }
        });

        show("datagrams", () -> {
            try (DatagramSocket a = new DatagramSocket(0, HERE); DatagramSocket b = new DatagramSocket(0, HERE)) {
                byte[] text = "a packet".getBytes();
                a.send(new DatagramPacket(text, text.length, HERE, b.getLocalPort()));
                DatagramPacket got = new DatagramPacket(new byte[100], 100);
                b.setSoTimeout(5000);
                b.receive(got);
                String first = new String(got.getData(), 0, got.getLength()) + " " + (got.getPort() == a.getLocalPort()) + " " + got.getAddress();
                b.setSoTimeout(200);
                try {
                    b.receive(got);
                } catch (SocketTimeoutException e) {
                    return first + " " + e.getMessage();
                }
                return first;
            }
        });
        show("datagram channel", () -> {
            try (DatagramChannel a = DatagramChannel.open().bind(new InetSocketAddress(HERE, 0));
                 DatagramChannel b = DatagramChannel.open().bind(new InetSocketAddress(HERE, 0))) {
                a.connect(b.getLocalAddress());
                a.write(new ByteBuffer[] { bytes("two "), bytes("parts") });
                ByteBuffer buffer = ByteBuffer.allocateDirect(50);
                SocketAddress from = b.receive(buffer);
                buffer.flip();
                String text = StandardCharsets.US_ASCII.decode(buffer).toString();
                a.disconnect();
                b.configureBlocking(false);
                buffer.clear();
                return text + " " + from.equals(a.getLocalAddress()) + " " + a.isConnected() + " " + b.receive(buffer)
                    + " " + (a.send(bytes("x"), b.getLocalAddress())) + " " + (b.socket().getLocalPort() != 0);
            }
        });

        show("channels", () -> {
            try (ServerSocketChannel server = ServerSocketChannel.open().bind(new InetSocketAddress(HERE, 0))) {
                Thread t = start(() -> {
                    try (SocketChannel s = server.accept()) {
                        String text = read(s, 11);
                        s.write(new ByteBuffer[] { bytes("got "), bytes(""), bytes(text) });
                    }
                    return null;
                });
                try (SocketChannel s = SocketChannel.open(server.getLocalAddress())) {
                    s.write(bytes("hello amiga"));
                    ByteBuffer[] parts = { ByteBuffer.allocate(4), ByteBuffer.allocateDirect(40) };
                    while (s.read(parts) >= 0) ;
                    t.join();
                    return parts[0].position() + " " + parts[1].position() + " " + s.isConnected();
                }
            }
        });
        show("channel closed by another thread", () -> {
            ServerSocketChannel server = ServerSocketChannel.open().bind(new InetSocketAddress(HERE, 0));
            start(() -> { Thread.sleep(200); server.close(); return null; });
            return server.accept();
        });
        show("channel interrupted", () -> {
            ServerSocketChannel server = ServerSocketChannel.open().bind(new InetSocketAddress(HERE, 0));
            Thread me = Thread.currentThread();
            start(() -> { Thread.sleep(200); me.interrupt(); return null; });
            try {
                return server.accept();
            } finally {
                Thread.interrupted();
            }
        });

        show("selector", NetworkTest::selector);
        show("selector alone", () -> {
            try (Selector selector = Selector.open()) {
                long begin = System.nanoTime();
                int ready = selector.select(300);
                boolean waited = System.nanoTime() - begin > 250000000L;
                start(() -> { Thread.sleep(200); selector.wakeup(); return null; });
                int woken = selector.select();
                return ready + " " + waited + " " + woken + " " + selector.selectNow() + " " + selector.isOpen();
            }
        });
        show("selector refused", () -> {
            int port;
            try (ServerSocket server = new ServerSocket(0, 5, HERE)) {
                port = server.getLocalPort();
            }
            try (Selector selector = Selector.open(); SocketChannel s = SocketChannel.open()) {
                s.configureBlocking(false);
                if (!s.connect(new InetSocketAddress(HERE, port))) {
                    s.register(selector, SelectionKey.OP_CONNECT);
                    selector.select(5000);
                }
                return s.finishConnect();
            }
        });
        show("pipe", () -> {
            Pipe pipe = Pipe.open();
            byte[] data = new byte[20000];
            new Random(6).nextBytes(data);
            Thread t = start(() -> {
                pipe.sink().write(ByteBuffer.wrap(data));
                pipe.sink().close();
                return null;
            });
            byte[] got = Channels.newInputStream(pipe.source()).readAllBytes();
            t.join();
            return got.length + " " + Arrays.equals(got, data);
        });

        show("asynchronous channels", () -> {
            try (AsynchronousServerSocketChannel server = AsynchronousServerSocketChannel.open().bind(new InetSocketAddress(HERE, 0));
                 AsynchronousSocketChannel client = AsynchronousSocketChannel.open()) {
                Future<AsynchronousSocketChannel> accepted = server.accept();
                client.connect(server.getLocalAddress()).get(5, TimeUnit.SECONDS);
                try (AsynchronousSocketChannel s = accepted.get(5, TimeUnit.SECONDS)) {
                    ByteBuffer buffer = ByteBuffer.allocate(20);
                    Future<Integer> read = s.read(buffer);
                    client.write(bytes("later")).get(5, TimeUnit.SECONDS);
                    return read.get(5, TimeUnit.SECONDS) + " " + new String(buffer.array(), 0, buffer.position());
                }
            }
        });
        show("file to a channel", () -> sendFile(true) + " / " + sendFile(false));
        show("URL", NetworkTest::http);
    }

    /* One thread serves three clients */
    static Object selector() throws Exception {
        try (Selector selector = Selector.open(); ServerSocketChannel server = ServerSocketChannel.open()) {
            server.bind(new InetSocketAddress(HERE, 0)).configureBlocking(false);
            server.register(selector, SelectionKey.OP_ACCEPT);
            SocketAddress address = server.getLocalAddress();
            ExecutorService clients = Executors.newFixedThreadPool(3);
            List<Future<String>> answers = new ArrayList<>();
            for (int i = 0; i < 3; i++) {
                String text = "client " + i;
                answers.add(clients.submit(() -> {
                    try (SocketChannel s = SocketChannel.open(address)) {
                        s.write(bytes(text));
                        return read(s, 8);
                    }
                }));
            }
            for (int ended = 0; ended < 3; ) {
                if (selector.select(10000) == 0) return "nothing happens";
                for (Iterator<SelectionKey> it = selector.selectedKeys().iterator(); it.hasNext(); ) {
                    SelectionKey key = it.next();
                    it.remove();
                    if (key.isAcceptable()) {
                        SocketChannel s = server.accept();
                        if (s == null) continue;
                        s.configureBlocking(false);
                        s.register(selector, SelectionKey.OP_READ, ByteBuffer.allocate(8));
                        continue;
                    }
                    SocketChannel s = (SocketChannel) key.channel();
                    ByteBuffer buffer = (ByteBuffer) key.attachment();
                    if (key.isReadable()) {
                        s.read(buffer);
                        if (!buffer.hasRemaining()) {
                            buffer.flip();
                            key.interestOps(SelectionKey.OP_WRITE);
                        }
                    } else if (key.isWritable()) {
                        s.write(buffer);
                        if (!buffer.hasRemaining()) {
                            s.close();
                            ended++;
                        }
                    }
                }
            }
            StringBuilder all = new StringBuilder();
            for (Future<String> answer : answers) all.append(answer.get()).append(' ');
            clients.shutdown();
            // (the keys of closed channels go with the next select(): 1 to 3 of them are still there)
            selector.selectNow();
            return all.append(selector.keys().size());
        }
    }

    /** A file goes to a channel that waits, and in parts to one that does not (so Tomcat sends large files) */
    static Object sendFile(boolean waits) throws Exception {
        byte[] data = new byte[300000];
        new Random(7).nextBytes(data);
        File file = File.createTempFile("send", ".bin");
        try (ServerSocketChannel server = ServerSocketChannel.open().bind(new InetSocketAddress(HERE, 0));
             FileOutputStream out = new FileOutputStream(file)) {
            out.write(data);
            out.close();
            byte[][] got = new byte[1][];
            Thread t = start(() -> {
                try (Socket s = new Socket(HERE, server.socket().getLocalPort())) {
                    // (the sender has to wait for the reader)
                    Thread.sleep(300);
                    got[0] = s.getInputStream().readAllBytes();
                }
                return null;
            });
            long at = 1000;
            try (FileChannel in = FileChannel.open(file.toPath()); SocketChannel to = server.accept(); Selector selector = Selector.open()) {
                to.configureBlocking(waits);
                if (!waits) to.register(selector, SelectionKey.OP_WRITE);
                while (at < data.length) {
                    if (!waits) {
                        selector.select();
                        selector.selectedKeys().clear();
                    }
                    at += in.transferTo(at, data.length - at, to);
                }
            }
            t.join();
            return at + " " + got[0].length + " " + Arrays.equals(got[0], Arrays.copyOfRange(data, 1000, data.length));
        } finally {
            file.delete();
        }
    }

    static Object http() throws Exception {
        try (ServerSocket server = new ServerSocket(0, 5, HERE)) {
            Thread t = start(() -> {
                for (int i = 0; i < 2; i++) try (Socket s = server.accept()) {
                    BufferedReader in = new BufferedReader(new InputStreamReader(s.getInputStream()));
                    String request = in.readLine();
                    while (!in.readLine().isEmpty()) ;
                    boolean found = request.startsWith("GET /page ");
                    String text = found ? "<p>from the server</p>" : "no such page";
                    s.getOutputStream().write(("HTTP/1.1 " + (found ? "200 OK" : "404 Not Found") + "\r\nContent-Type: text/html\r\nContent-Length: "
                        + text.length() + "\r\nConnection: close\r\n\r\n" + text).getBytes());
                }
                return null;
            });
            String base = "http://127.0.0.1:" + server.getLocalPort();
            URLConnection connection = new URL(base + "/page").openConnection(Proxy.NO_PROXY);
            String text = new String(connection.getInputStream().readAllBytes());
            HttpURLConnection missing = (HttpURLConnection) new URL(base + "/other").openConnection(Proxy.NO_PROXY);
            String result = connection.getContentType() + " " + text + " " + missing.getResponseCode() + " " + missing.getResponseMessage();
            t.join();
            return result;
        }
    }
}
