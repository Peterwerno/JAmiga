/*
 * RemoteObjectInvocationHandler.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package java.rmi.server;

import de.jamiga.rmi.Exports;
import java.io.InvalidObjectException;
import java.io.ObjectInputStream;
import java.lang.reflect.InvocationHandler;
import java.lang.reflect.Method;
import java.lang.reflect.Proxy;
import java.rmi.Remote;
import java.rmi.UnexpectedException;

/**
 * Makes a proxy a stub. It came with Java 5, but servers with a newer Java
 * send such stubs, and it saves programs the work with rmic.
 */
public class RemoteObjectInvocationHandler extends RemoteObject implements InvocationHandler {
    private static final long serialVersionUID = 2L;

    private static final Object[] NONE = {};

    public RemoteObjectInvocationHandler(RemoteRef ref) {
        super(ref);
        if(ref == null) throw new NullPointerException();
    }

    public Object invoke(Object proxy, Method method, Object[] args) throws Throwable {
        if(method.getDeclaringClass() == Object.class) {
            String name = method.getName();
            if(name.equals("hashCode")) return new Integer(hashCode());
            if(name.equals("equals")) {
                Object obj = args[0];
                return Boolean.valueOf(proxy == obj || obj != null && Proxy.isProxyClass(obj.getClass()) && equals(Proxy.getInvocationHandler(obj)));
            }
            if(name.equals("toString")) return text(proxy);
            throw new IllegalArgumentException("unexpected Object method: " + method);
        }
        if(!(proxy instanceof Remote)) throw new IllegalArgumentException("proxy not Remote instance");
        try {
            return ref.invoke((Remote)proxy, method, args == null ? NONE : args, Exports.hash(method));
        }
        catch(RuntimeException e) {
            throw e;
        }
        catch(Exception e) {
            // Only what the interface of the stub declares
            Class[] declared;
            try {
                declared = proxy.getClass().getMethod(method.getName(), method.getParameterTypes()).getExceptionTypes();
            }
            catch(NoSuchMethodException x) {
                throw (IllegalArgumentException)new IllegalArgumentException().initCause(x);
            }
            for(int i = 0; i < declared.length; i++) if(declared[i].isInstance(e)) throw e;
            throw new UnexpectedException("unexpected exception", e);
        }
    }

    private String text(Object proxy) {
        Class[] c = proxy.getClass().getInterfaces();
        if(c.length == 0) return "Proxy[" + this + "]";
        String name = c[0].getName();
        if(name.equals("java.rmi.Remote") && c.length > 1) name = c[1].getName();
        return "Proxy[" + name.substring(name.lastIndexOf('.') + 1) + "," + this + "]";
    }

    private void readObjectNoData() throws InvalidObjectException {
        throw new InvalidObjectException("no data in stream; class: " + getClass().getName());
    }
}
