/*
 * UnicastRef2.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.rmi;

import java.io.IOException;
import java.io.ObjectInput;
import java.io.ObjectOutput;
import java.rmi.server.ObjID;

/** A reference with a socket factory, which goes with it. */
public class UnicastRef2 extends UnicastRef {
    private static final long serialVersionUID = 1;

    public UnicastRef2() {
    }

    UnicastRef2(Endpoint endpoint, ObjID id) {
        super(endpoint, id);
    }

    public String getRefClass(ObjectOutput out) {
        return "UnicastRef2";
    }

    public void writeExternal(ObjectOutput out) throws IOException {
        write(out, true);
    }

    public void readExternal(ObjectInput in) throws IOException, ClassNotFoundException {
        read(in, true);
    }
}
