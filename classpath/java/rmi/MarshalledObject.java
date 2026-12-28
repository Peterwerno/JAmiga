/*
 * MarshalledObject.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package java.rmi;

import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.ObjectInputStream;
import java.io.ObjectOutputStream;
import java.io.Serializable;
import java.util.Arrays;

/** An object in its serialized form. There is no RMI: no places for its classes. */
public final class MarshalledObject implements Serializable {
    private static final long serialVersionUID = 8988374069173025854L;

    private byte[] objBytes;
    private byte[] locBytes;
    private int hash;

    public MarshalledObject(Object obj) throws IOException {
        if(obj == null) {
            hash = 13;
            return;
        }
        ByteArrayOutputStream bytes = new ByteArrayOutputStream();
        ObjectOutputStream out = new ObjectOutputStream(bytes);
        out.writeObject(obj);
        out.close();
        objBytes = bytes.toByteArray();
        for(int i = 0; i < objBytes.length; i++) hash = 31 * hash + objBytes[i];
    }

    /** A new copy of the object */
    public Object get() throws IOException, ClassNotFoundException {
        if(objBytes == null) return null;
        return new ObjectInputStream(new ByteArrayInputStream(objBytes)).readObject();
    }

    public boolean equals(Object obj) {
        return obj instanceof MarshalledObject && Arrays.equals(objBytes, ((MarshalledObject)obj).objBytes);
    }

    public int hashCode() {
        return hash;
    }
}
