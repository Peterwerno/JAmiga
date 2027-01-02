// Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).

import java.io.File;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.util.Enumeration;
import java.util.HashMap;
import java.util.Map;
import java.util.Properties;
import java.util.zip.CRC32;
import java.util.zip.ZipEntry;
import java.util.zip.ZipFile;

/**
 * NetBeans reads all classes of Java before it runs the first program, and again
 * after each installation of Java, as they have a new date then. This takes
 * minutes on an Amiga. index.zip has the result (ci/netbeans29-index.sh), here
 * it only gets the date and the path of the Java at hand.
 */
class Index {
    /** In index.zip: which lib/modules it belongs to */
    static final String LIBRARY = "library";
    /** In the files of index.zip: the date of lib/modules */
    private static final String DATE = "@DATE@";
    /** The start of lib/modules has the sizes and places of all classes */
    private static final int START = 4 << 20;

    /** Size and checksum of lib/modules */
    static String library(File modules) throws IOException {
        CRC32 sum = new CRC32();

        try(InputStream in = Files.newInputStream(modules.toPath())) { sum.update(in.readNBytes(START)); }
        return modules.length() + " " + Long.toHexString(sum.getValue());
    }

    /** Puts the index into the cache of NetBeans if there is none for this Java */
    static void install(File zip, File java, File cache) throws IOException {
        File modules = new File(java, "lib/modules"), index = new File(cache, "index"), segments = new File(index, "segments");
        String prefix = "nbjrt:" + java.toURI() + "!/modules/", date = Long.toString(modules.lastModified());
        Properties names = new Properties();
        Map<String, String> drawers = new HashMap<>();
        int last = 0;

        if(!zip.isFile() || !modules.isFile()) return;
        if(segments.isFile()) try(InputStream in = Files.newInputStream(segments.toPath())) { names.load(in); }
        for(String name : names.stringPropertyNames()) {
            drawers.put(names.getProperty(name), name);
            if(name.matches("s[0-9]{1,8}")) last = Math.max(last, Integer.parseInt(name.substring(1)));
        }
        String base = drawers.get(prefix + "java.base/");
        if(base != null && dated(new File(index, base + "/java"), date)) return;
        try(ZipFile in = new ZipFile(zip)) {
            if(!library(modules).equals(new String(read(in, in.getEntry(LIBRARY)), StandardCharsets.ISO_8859_1).trim())) return;
            System.out.println("Das Verzeichnis der Java-Klassen wird eingerichtet ...");
            System.out.println("Setting up the index of the Java classes ...");
            Map<String, File> done = new HashMap<>();
            for(Enumeration<? extends ZipEntry> all = in.entries(); all.hasMoreElements(); ) {
                ZipEntry entry = all.nextElement();
                int slash = entry.getName().indexOf('/');
                if(slash < 0) continue;
                String module = entry.getName().substring(0, slash);
                File drawer = done.get(module);
                if(drawer == null) {
                    String url = prefix + module + "/", name = drawers.get(url);
                    if(name == null) names.setProperty(name = "s" + ++last, url);
                    done.put(module, drawer = new File(index, name));
                    delete(drawer);
                }
                File file = new File(drawer, entry.getName().substring(slash + 1));
                if(entry.isDirectory()) { file.mkdirs(); continue; }
                file.getParentFile().mkdirs();
                byte[] data = read(in, entry);
                if(file.getName().endsWith(".properties"))
                    data = new String(data, StandardCharsets.ISO_8859_1).replace(DATE, date).getBytes(StandardCharsets.ISO_8859_1);
                Files.write(file.toPath(), data);
            }
        }
        // (the last step: without an entry here NetBeans makes its own)
        try(OutputStream out = Files.newOutputStream(segments.toPath())) { names.store(out, null); }
    }

    /** Is this the index of a library with this date? */
    private static boolean dated(File drawer, String date) throws IOException {
        File[] versions = drawer.listFiles();

        if(versions != null) for(File version : versions) {
            File file = new File(version, "timestamps.properties");
            if(file.isFile() && Files.readString(file.toPath(), StandardCharsets.ISO_8859_1).contains("=" + date)) return true;
        }
        return false;
    }

    private static byte[] read(ZipFile zip, ZipEntry entry) throws IOException {
        try(InputStream in = zip.getInputStream(entry)) { return in.readAllBytes(); }
    }

    private static void delete(File file) {
        File[] files = file.listFiles();

        if(files != null) for(File f : files) delete(f);
        file.delete();
    }

    /**
     * For ci/netbeans29-index.sh: java -cp start.jar Index CACHE MODULES OUT
     * writes the files for OUT (a drawer) from the cache of a NetBeans that has read MODULES
     */
    public static void main(String[] args) throws IOException {
        File index = new File(args[0], "index"), modules = new File(args[1]), out = new File(args[2]);
        String date = Long.toString(modules.lastModified() / 1000 * 1000), mark = "!/modules/";
        Properties names = new Properties();

        try(InputStream in = Files.newInputStream(new File(index, "segments").toPath())) { names.load(in); }
        for(String name : names.stringPropertyNames()) {
            String url = names.getProperty(name);
            if(!url.startsWith("nbjrt:")) continue;
            File from = new File(index, name), to = new File(out, url.substring(url.indexOf(mark) + mark.length(), url.length() - 1));
            try(var files = Files.walk(from.toPath())) {
                for(var path : (Iterable<java.nio.file.Path>)files.sorted()::iterator) {
                    File file = new File(to, from.toPath().relativize(path).toString());
                    if(Files.isDirectory(path)) { file.mkdirs(); continue; }
                    byte[] data = Files.readAllBytes(path);
                    if(file.getName().endsWith(".properties")) {
                        String text = new String(data, StandardCharsets.ISO_8859_1);
                        if(file.getName().equals("timestamps.properties") && !text.contains("=" + date)) throw new IOException(path + " has another date than " + modules);
                        data = text.replace("=" + date, "=" + DATE).getBytes(StandardCharsets.ISO_8859_1);
                    }
                    Files.write(file.toPath(), data);
                }
            }
        }
        Files.writeString(new File(out, LIBRARY).toPath(), library(modules) + "\n");
    }
}
