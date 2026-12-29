/*
 * MarshalledObject.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package java.rmi;

import de.jamiga.rmi.MarshalledBytes;
import java.io.IOException;
import java.io.Serializable;
import java.util.Arrays;

/** An object in its serialized form, with the places of its classes. */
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
        byte[][] b = MarshalledBytes.write(obj);
        objBytes = b[0];
        locBytes = b[1];
        for(int i = 0; i < objBytes.length; i++) hash = 31 * hash + objBytes[i];
    }

    /** A new copy of the object */
    public Object get() throws IOException, ClassNotFoundException {
        return objBytes == null ? null : MarshalledBytes.read(objBytes, locBytes);
    }

    public boolean equals(Object obj) {
        return obj instanceof MarshalledObject && Arrays.equals(objBytes, ((MarshalledObject)obj).objBytes);
    }

    public int hashCode() {
        return hash;
    }
}
