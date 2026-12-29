/*
 * ReferenceWrapper_Stub.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package com.sun.jndi.rmi.registry;

import java.lang.reflect.Method;
import java.rmi.RemoteException;
import java.rmi.UnexpectedException;
import java.rmi.server.RemoteRef;
import java.rmi.server.RemoteStub;
import javax.naming.NamingException;
import javax.naming.Reference;

/** As rmic makes it: the JDK has this class, too, and sends it. */
public final class ReferenceWrapper_Stub extends RemoteStub implements RemoteReference {
    private static final long serialVersionUID = 2;

    private static Method method;

    static {
        try {
            method = RemoteReference.class.getMethod("getReference", new Class[0]);
        }
        catch(NoSuchMethodException e) {
            throw new NoSuchMethodError(e.getMessage());
        }
    }

    public ReferenceWrapper_Stub(RemoteRef ref) {
        super(ref);
    }

    public Reference getReference() throws NamingException, RemoteException {
        try {
            return (Reference)ref.invoke(this, method, null, de.jamiga.rmi.Exports.hash(method));
        }
        catch(RuntimeException e) {
            throw e;
        }
        catch(RemoteException e) {
            throw e;
        }
        catch(NamingException e) {
            throw e;
        }
        catch(Exception e) {
            throw new UnexpectedException("undeclared checked exception", e);
        }
    }
}
