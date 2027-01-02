// Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).

import java.net.URI;
import java.nio.file.FileSystem;
import java.nio.file.FileSystems;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.List;
import java.util.stream.Collectors;
import java.util.stream.Stream;

/** The class library as a file system, as javac and NetBeans list it (ImageReader is changed, see ci/java17-classes.sh) */
public class ModulesTest {
    public static void main(String[] args) throws Exception {
        FileSystem jrt = FileSystems.getFileSystem(URI.create("jrt:/"));

        // one file first, so that its drawer is known before it is listed
        System.out.println(Files.size(jrt.getPath("/modules/java.base/java/util/zip/ZipFile.class")) > 1000);
        System.out.println(Files.isDirectory(jrt.getPath("/modules/java.base/java/util/zip")));
        for(String name : new String[] {"/modules/java.base/java/util", "/modules/java.logging", "/modules/java.base/java/net"}) {
            List<Path> all;
            int known = 0;

            try(Stream<Path> walk = Files.walk(jrt.getPath(name))) { all = walk.sorted().collect(Collectors.toList()); }
            for(Path p : all) {
                byte[] data = Files.isDirectory(p) ? null : Files.readAllBytes(p);

                if(data == null || data.length == Files.size(p) && (!p.toString().endsWith(".class") || data[0] == (byte)0xCA)) known++;
            }
            System.out.println(name + ": " + all.size() + " " + known + " " + all.toString().hashCode());
            System.out.println(all.get(1) + " " + all.get(1).getFileName() + " " + all.get(all.size() - 1));
        }
        try(Stream<Path> list = Files.list(jrt.getPath("/modules/java.xml"))) { System.out.println(list.sorted().collect(Collectors.toList())); }
        System.out.println(Files.exists(jrt.getPath("/modules/java.base/java/util/Nothing.class")));
        // The modules of these packages
        try(Stream<Path> list = Files.list(jrt.getPath("/packages/java.util.logging"))) { System.out.println(list.collect(Collectors.toList())); }
    }
}
