/*
 * VMObjectInputStream.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package java.io;

import java.lang.reflect.Constructor;

/** What ObjectInputStream needs from the VM. */
final class VMObjectInputStream {
    static {
        System.loadLibrary("javaio");
    }

    /** SecurityManager.currentClassLoader() is protected */
    private static class Loader extends SecurityManager {
        ClassLoader current() {
            return currentClassLoader();
        }
    }

    private static final Loader loader = new Loader();

    /** The class loader of the program that called, null = only system classes */
    static ClassLoader currentClassLoader() {
        return loader.current();
    }

    /** A new object on which only this constructor of a superclass was run */
    static Object allocateObject(Class clazz, Class constrClass, Constructor constructor) throws InstantiationException {
        return allocateObject(clazz, constrClass);
    }

    private static native Object allocateObject(Class clazz, Class constrClass) throws InstantiationException;
}
