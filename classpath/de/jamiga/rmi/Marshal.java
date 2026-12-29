/*
 * Marshal.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.rmi;

import java.io.IOException;
import java.lang.reflect.Method;
import java.io.ObjectInput;
import java.io.ObjectOutput;
import gnu.java.security.provider.SHA;
import java.io.ByteArrayOutputStream;
import java.io.DataOutputStream;
import java.util.WeakHashMap;

/** Arguments and results in the streams, and the numbers of the methods. */
final class Marshal {
    private Marshal() {
    }

    static void write(ObjectOutput out, Class type, Object value) throws IOException {
        if(!type.isPrimitive()) out.writeObject(value);
        else if(type == Integer.TYPE) out.writeInt(((Integer)value).intValue());
        else if(type == Boolean.TYPE) out.writeBoolean(((Boolean)value).booleanValue());
        else if(type == Long.TYPE) out.writeLong(((Long)value).longValue());
        else if(type == Double.TYPE) out.writeDouble(((Double)value).doubleValue());
        else if(type == Float.TYPE) out.writeFloat(((Float)value).floatValue());
        else if(type == Byte.TYPE) out.writeByte(((Byte)value).byteValue());
        else if(type == Character.TYPE) out.writeChar(((Character)value).charValue());
        else if(type == Short.TYPE) out.writeShort(((Short)value).shortValue());
    }

    static Object read(ObjectInput in, Class type) throws IOException, ClassNotFoundException {
        if(!type.isPrimitive()) return in.readObject();
        if(type == Integer.TYPE) return new Integer(in.readInt());
        if(type == Boolean.TYPE) return Boolean.valueOf(in.readBoolean());
        if(type == Long.TYPE) return new Long(in.readLong());
        if(type == Double.TYPE) return new Double(in.readDouble());
        if(type == Float.TYPE) return new Float(in.readFloat());
        if(type == Byte.TYPE) return new Byte(in.readByte());
        if(type == Character.TYPE) return new Character(in.readChar());
        if(type == Short.TYPE) return new Short(in.readShort());
        return null;    // void
    }

    private static void appendType(StringBuffer s, Class type) {
        while(type.isArray()) {
            s.append('[');
            type = type.getComponentType();
        }
        if(type == Void.TYPE) s.append('V');
        else if(type == Integer.TYPE) s.append('I');
        else if(type == Boolean.TYPE) s.append('Z');
        else if(type == Long.TYPE) s.append('J');
        else if(type == Double.TYPE) s.append('D');
        else if(type == Float.TYPE) s.append('F');
        else if(type == Byte.TYPE) s.append('B');
        else if(type == Character.TYPE) s.append('C');
        else if(type == Short.TYPE) s.append('S');
        else s.append('L').append(type.getName().replace('.', '/')).append(';');
    }

    /** Descriptor as in a class file, e.g. (ILjava/lang/String;)V */
    static String descriptor(Method m) {
        StringBuffer s = new StringBuffer();
        Class[] p = m.getParameterTypes();
        s.append('(');
        for(int i = 0; i < p.length; i++) appendType(s, p[i]);
        s.append(')');
        appendType(s, m.getReturnType());
        return s.toString();
    }

    /** The number of a method in a call: the start of the SHA-1 of its name and descriptor */
    static long hash(Method m) {
        ByteArrayOutputStream bytes = new ByteArrayOutputStream(80);
        try {
            new DataOutputStream(bytes).writeUTF(m.getName() + descriptor(m));
        }
        catch(IOException e) {
            throw new Error(e.toString());
        }
        byte[] sha = new SHA().digest(bytes.toByteArray());
        long h = 0;
        for(int i = 7; i >= 0; i--) h = h << 8 | sha[i] & 255;
        return h;
    }

    /** Class -> HashMap of Method -> Long */
    private static final WeakHashMap known = new WeakHashMap();

    /** The same, remembered for the next call */
    static long knownHash(Method m) {
        synchronized(known) {
            // (the class is weak only if the methods are, too: they know it)
            java.lang.ref.SoftReference r = (java.lang.ref.SoftReference)known.get(m.getDeclaringClass());
            java.util.HashMap map = r == null ? null : (java.util.HashMap)r.get();
            if(map == null) known.put(m.getDeclaringClass(), new java.lang.ref.SoftReference(map = new java.util.HashMap()));
            Long h = (Long)map.get(m);
            if(h == null) map.put(m, h = new Long(hash(m)));
            return h.longValue();
        }
    }
}
