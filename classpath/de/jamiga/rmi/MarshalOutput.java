/*
 * MarshalOutput.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.rmi;

import java.io.IOException;
import java.io.ObjectOutputStream;
import java.io.OutputStream;
import java.rmi.Remote;
import java.rmi.server.RMIClassLoader;
import java.rmi.server.RemoteStub;
import java.util.ArrayList;

/** Writes objects for another VM: with the place of their classes, and stubs instead of remote objects. */
class MarshalOutput extends ObjectOutputStream {
    /** Where it goes, null for a MarshalledObject */
    final Connection connection;
    /** For a result: what must live until it has arrived. null: not a result */
    ArrayList kept;

    MarshalOutput(OutputStream out, Connection connection, boolean result) throws IOException {
        super(out);
        this.connection = connection;
        if(result) kept = new ArrayList();
        enableReplaceObject(true);
        useProtocolVersion(PROTOCOL_VERSION_2);
    }

    protected Object replaceObject(Object obj) throws IOException {
        if(obj instanceof Remote && !(obj instanceof RemoteStub)) {
            Target t = Target.find((Remote)obj);
            if(t != null) {
                if(kept != null) kept.add(obj);
                return t.stub;
            }
        }
        return obj;
    }

    protected void annotateClass(Class c) throws IOException {
        writeLocation(RMIClassLoader.getClassAnnotation(c));
    }

    protected void annotateProxyClass(Class c) throws IOException {
        annotateClass(c);
    }

    void writeLocation(String location) throws IOException {
        writeObject(location);
    }
}
