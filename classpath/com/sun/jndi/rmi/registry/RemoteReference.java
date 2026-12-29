/*
 * RemoteReference.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package com.sun.jndi.rmi.registry;

import java.rmi.Remote;
import java.rmi.RemoteException;
import javax.naming.NamingException;
import javax.naming.Reference;

/** A javax.naming.Reference in an RMI registry, which takes remote objects only. */
public interface RemoteReference extends Remote {
    Reference getReference() throws NamingException, RemoteException;
}
