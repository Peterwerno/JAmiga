/*
 * MarshalledBytes.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.rmi;

import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.ObjectInputStream;
import java.io.ObjectOutputStream;

/** The two streams of a MarshalledObject: the object, and where its classes are. */
public final class MarshalledBytes {
    private MarshalledBytes() {
    }

    /** The places are null if there are none */
    public static byte[][] write(Object obj) throws IOException {
        ByteArrayOutputStream bytes = new ByteArrayOutputStream();
        ByteArrayOutputStream locations = new ByteArrayOutputStream();
        Out out = new Out(bytes, locations);
        out.writeObject(obj);
        out.flush();
        out.locations.flush();
        return new byte[][] {bytes.toByteArray(), out.any ? locations.toByteArray() : null};
    }

    public static Object read(byte[] bytes, byte[] locations) throws IOException, ClassNotFoundException {
        In in = new In(bytes, locations);
        Object obj = in.readObject();
        in.done();
        return obj;
    }

    private static final class Out extends MarshalOutput {
        final ObjectOutputStream locations;
        boolean any;

        Out(ByteArrayOutputStream out, ByteArrayOutputStream loc) throws IOException {
            super(out, null, false);
            locations = new ObjectOutputStream(loc);
        }

        void writeLocation(String location) throws IOException {
            any |= location != null;
            locations.writeObject(location);
        }
    }

    private static final class In extends MarshalInput {
        private final ObjectInputStream locations;

        In(byte[] bytes, byte[] loc) throws IOException {
            super(new ByteArrayInputStream(bytes));
            locations = loc == null ? null : new ObjectInputStream(new ByteArrayInputStream(loc));
        }

        String readLocation() throws IOException, ClassNotFoundException {
            return locations == null ? null : (String)locations.readObject();
        }
    }
}
