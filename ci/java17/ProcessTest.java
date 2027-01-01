import java.io.*;
import java.nio.file.*;
import java.util.*;

/** Programs started by a program: itself, with arguments, input, output, files and a result. */
public class ProcessTest {
    static List<String> command(String... args) {
        List<String> list = new ArrayList<>(List.of(System.getProperty("java.home") + "/bin/java", "-cp", "test", "ProcessTest"));
        list.addAll(List.of(args));
        return list;
    }

    static String read(InputStream in) throws IOException {
        return new String(in.readAllBytes(), "ISO-8859-1").replace("\r", "");
    }

    /* What the started program does */
    static void child(String[] args) throws Exception {
        for(String a : args) System.out.println("<" + a + ">");
        if(args[0].equals("in")) {
            BufferedReader in = new BufferedReader(new InputStreamReader(System.in));
            for(String line; (line = in.readLine()) != null; ) System.out.println("read " + line);
        }
        if(args[0].equals("much")) for(int i = 0; i < 9000; i++) System.out.println("line number " + i);
        System.out.flush();
        System.exit(args.length);
    }

    public static void main(String[] args) throws Exception {
        if(args.length > 0) {
            child(args);
            return;
        }
        Process p = new ProcessBuilder(command("one", "two words", "a*b", "x;y", "quo\"te")).start();
        p.getOutputStream().close();
        System.out.print(read(p.getInputStream()));
        System.out.println("result " + p.waitFor() + " " + p.exitValue() + " " + p.isAlive());

        p = new ProcessBuilder(command("in")).redirectErrorStream(true).start();
        try(Writer w = new OutputStreamWriter(p.getOutputStream())) {
            for(int i = 0; i < 5; i++) w.write("input " + i + "\n");
        }
        System.out.print(read(p.getInputStream()));
        System.out.println("result " + p.waitFor());

        p = Runtime.getRuntime().exec(command("much", "2").toArray(new String[0]));
        p.getOutputStream().close();
        String text = read(p.getInputStream());
        System.out.println(text.length() + " " + text.hashCode() + ", result " + p.waitFor());

        File in = new File("process1.txt"), out = new File("process2.txt");
        Files.writeString(in.toPath(), "first\nsecond\n");
        p = new ProcessBuilder(command("in", "file")).redirectInput(in).redirectOutput(out).start();
        System.out.println("result " + p.waitFor() + ", " + p.getInputStream().read());
        for(int i = 0; i < 50 && out.length() < 40; i++) Thread.sleep(100);
        System.out.print(Files.readString(out.toPath()));
        in.delete();
        out.delete();

        try {
            new ProcessBuilder("no-such-command", "x").start();
            System.out.println("started?");
        }
        catch(IOException e) {
            System.out.println("no such command");
        }
        try {
            new ProcessBuilder(command("x")).directory(new File("no-such-dir")).start();
            System.out.println("started?");
        }
        catch(IOException e) {
            System.out.println("no such directory");
        }
    }
}
