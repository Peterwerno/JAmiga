// Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).

import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.DataInputStream;
import java.io.DataOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.util.Map;
import java.util.zip.ZipEntry;
import java.util.zip.ZipInputStream;
import java.util.zip.ZipOutputStream;

/**
 * Lets Ant and NetBeans understand class paths of the Amiga: two classes use
 * VolumeTokenizer instead of StringTokenizer afterwards.
 */
class Paths {
    private static final String NAME = "VolumeTokenizer";

    static void change(File netbeans) throws IOException {
        change(new File(netbeans, "extide/ant/lib/ant.jar"), "org/apache/tools/ant/", "PathTokenizer");
        change(new File(netbeans, "ide/modules/org-netbeans-modules-project-ant.jar"), "org/netbeans/spi/project/support/ant/", "PropertyUtils");
    }

    private static void change(File jar, String place, String user) throws IOException {
        File copy = new File(jar.getParentFile(), "new.tmp");

        try(ZipInputStream in = new ZipInputStream(new FileInputStream(jar)); ZipOutputStream out = new ZipOutputStream(new FileOutputStream(copy))) {
            out.setLevel(1);
            for(ZipEntry e; (e = in.getNextEntry()) != null; ) {
                byte[] data = in.readAllBytes();

                if(e.getName().equals(place + NAME + ".class")) continue;	// (done before)
                if(e.getName().equals(place + user + ".class")) data = rename(data, Map.of(
                    "java/util/StringTokenizer", place + NAME, "Ljava/util/StringTokenizer;", "L" + place + NAME + ";"));
                ZipEntry to = new ZipEntry(e.getName());
                to.setTime(e.getTime());
                out.putNextEntry(to);
                out.write(data);
            }
            try(InputStream own = Paths.class.getResourceAsStream(NAME + ".class")) {
                out.putNextEntry(new ZipEntry(place + NAME + ".class"));
                out.write(rename(own.readAllBytes(), Map.of(NAME, place + NAME)));
            }
        }
        if(!jar.delete() || !copy.renameTo(jar)) throw new IOException(jar + " cannot be changed");
    }

    /** Other names in the constants of a class file */
    static byte[] rename(byte[] data, Map<String, String> names) throws IOException {
        DataInputStream in = new DataInputStream(new ByteArrayInputStream(data));
        ByteArrayOutputStream bytes = new ByteArrayOutputStream(data.length + 100);
        DataOutputStream out = new DataOutputStream(bytes);

        out.writeLong(in.readLong());
        int count = in.readUnsignedShort();
        out.writeShort(count);
        for(int i = 1; i < count; i++) {
            int tag = in.readUnsignedByte();

            out.writeByte(tag);
            switch(tag) {
                case 1: {	// Utf8
                    String text = in.readUTF();
                    out.writeUTF(names.getOrDefault(text, text));
                    break;
                }
                case 5: case 6:	// long, double: two places
                    i++;
                    out.writeLong(in.readLong());
                    break;
                case 7: case 8: case 16: case 19: case 20:
                    out.writeShort(in.readShort());
                    break;
                case 15:
                    out.writeByte(in.readByte());
                    out.writeShort(in.readShort());
                    break;
                default:
                    out.writeInt(in.readInt());
            }
        }
        in.transferTo(out);
        return bytes.toByteArray();
    }
}
