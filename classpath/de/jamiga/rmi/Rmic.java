/*
 * Rmic.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.rmi;

import java.io.BufferedWriter;
import java.io.ByteArrayOutputStream;
import java.io.DataOutputStream;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.OutputStreamWriter;
import java.io.PrintWriter;
import java.lang.reflect.Method;
import java.lang.reflect.Modifier;
import java.net.URL;
import java.net.URLClassLoader;
import java.rmi.Remote;
import java.rmi.RemoteException;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Comparator;
import java.util.HashMap;
import java.util.List;
import java.util.StringTokenizer;

/**
 * The command rmic: makes the stub classes of remote objects, as rmic -v1.2
 * of the JDK. It writes the class files itself, no compiler is needed.
 */
public final class Rmic {
    /** What is wrong with the classes or arguments */
    private static final class Problem extends Exception {
        Problem(String s) {
            super(s);
        }
    }

    /** A method of the stub */
    private static final class Entry {
        Method method;
        /** the declared exceptions, common to all interfaces that have the method */
        List exceptions;
        String field;
    }

    private static final String REMOTE_REF = "java/rmi/server/RemoteRef";
    private static final String METHOD = "Ljava/lang/reflect/Method;";
    private static final Class[] PRIMITIVES = {Boolean.TYPE, Byte.TYPE, Character.TYPE, Short.TYPE, Integer.TYPE, Long.TYPE, Float.TYPE, Double.TYPE};
    private static final Class[] BOXES = {Boolean.class, Byte.class, Character.class, Short.class, Integer.class, Long.class, Float.class, Double.class};
    /** offset of the load and return instructions (iload, lload, fload, dload) */
    private static final int[] KINDS = {0, 0, 0, 0, 0, 1, 2, 3};

    private final Class impl;
    private final String name;
    private final Class[] interfaces;
    private final Entry[] entries;

    private Rmic(Class c) throws Problem {
        if(c.isInterface()) throw new Problem(c.getName() + " is an interface; rmic needs the class that implements it");
        if(!Remote.class.isAssignableFrom(c)) throw new Problem(c.getName() + " does not implement an interface that extends java.rmi.Remote");
        Class r = Target.remoteClass(c);
        if(r != c) throw new Problem(c.getName() + " does not itself implement a remote interface; use rmic for " + r.getName());
        impl = c;
        name = c.getName() + "_Stub";
        ArrayList all = new ArrayList();
        for(Class k = c; k != null; k = k.getSuperclass()) {
            Class[] i = k.getInterfaces();
            for(int n = 0; n < i.length; n++) if(Remote.class.isAssignableFrom(i[n]) && !all.contains(i[n])) all.add(i[n]);
        }
        interfaces = (Class[])all.toArray(new Class[all.size()]);
        HashMap found = new HashMap();
        for(int i = 0; i < interfaces.length; i++) add(found, interfaces[i].getMethods());
        entries = (Entry[])found.values().toArray(new Entry[found.size()]);
        Arrays.sort(entries, new Comparator() {
            public int compare(Object a, Object b) {
                Method x = ((Entry)a).method, y = ((Entry)b).method;
                int n = x.getName().compareTo(y.getName());
                return n != 0 ? n : Marshal.descriptor(x).compareTo(Marshal.descriptor(y));
            }
        });
        for(int i = 0; i < entries.length; i++) entries[i].field = "$method_" + entries[i].method.getName() + "_" + i;
    }

    private void add(HashMap found, Method[] m) throws Problem {
        for(int i = 0; i < m.length; i++) {
            List e = Arrays.asList(m[i].getExceptionTypes());
            boolean ok = false;
            for(int k = 0; k < e.size(); k++) ok |= ((Class)e.get(k)).isAssignableFrom(RemoteException.class);
            if(!ok) throw new Problem(impl.getName() + " is not a valid remote implementation: the method " + m[i].getDeclaringClass().getName()
                + "." + m[i].getName() + " must throw java.rmi.RemoteException");
            String key = m[i].getName() + Marshal.descriptor(m[i]);
            Entry old = (Entry)found.get(key);
            if(old == null) {
                found.put(key, old = new Entry());
                old.method = m[i];
                old.exceptions = e;
            }
            else {
                ArrayList common = new ArrayList();
                common(common, old.exceptions, e);
                common(common, e, old.exceptions);
                old.exceptions = common;
            }
        }
    }

    /** Those of a that b allows, too */
    private static void common(List result, List a, List b) {
        for(int i = 0; i < a.size(); i++)
            for(int k = 0; k < b.size(); k++)
                if(((Class)b.get(k)).isAssignableFrom((Class)a.get(i)) && !result.contains(a.get(i))) result.add(a.get(i));
    }

    /** What the stub passes on; everything else becomes an UnexpectedException */
    private static List rethrown(Entry e) {
        ArrayList l = new ArrayList();
        l.add(RuntimeException.class);
        l.add(RemoteException.class);
        l.addAll(e.exceptions);
        for(int i = l.size() - 1; i >= 0; i--)
            for(int k = 0; k < l.size(); k++) {
                Class a = (Class)l.get(i), b = (Class)l.get(k);
                if(i != k && b.isAssignableFrom(a) && (a != b || k < i) || Error.class.isAssignableFrom(a)) {
                    l.remove(i);
                    break;
                }
            }
        return l;
    }

    private static boolean takesAll(List rethrown) {
        return rethrown.contains(Exception.class) || rethrown.contains(Throwable.class);
    }

    private static int primitive(Class c) {
        for(int i = 0; i < PRIMITIVES.length; i++) if(PRIMITIVES[i] == c) return i;
        return -1;
    }

    private static String internal(Class c) {
        return c.getName().replace('.', '/');
    }

    private static String descriptor(Class c) {
        StringBuffer s = new StringBuffer();
        Marshal.appendType(s, c);
        return s.toString();
    }

    // ----- the class file -----

    private final ByteArrayOutputStream poolBytes = new ByteArrayOutputStream();
    private final DataOutputStream pool = new DataOutputStream(poolBytes);
    private final HashMap poolIndex = new HashMap();
    private int poolCount = 1;

    /** The code of a method */
    private ByteArrayOutputStream codeBytes;
    private DataOutputStream code;

    private Integer known(String key) {
        return (Integer)poolIndex.get(key);
    }

    private int added(String key, int size) {
        int n = poolCount;
        poolCount += size;
        if(poolCount > 65535) throw new IllegalStateException("too many methods");
        poolIndex.put(key, new Integer(n));
        return n;
    }

    private int utf(String s) throws IOException {
        Integer i = known("u" + s);
        if(i != null) return i.intValue();
        pool.writeByte(1);
        pool.writeUTF(s);
        return added("u" + s, 1);
    }

    /** a class (tag 7) or a string (8) */
    private int named(int tag, String s) throws IOException {
        Integer i = known(tag + s);
        if(i != null) return i.intValue();
        int u = utf(s);
        pool.writeByte(tag);
        pool.writeShort(u);
        return added(tag + s, 1);
    }

    private int number(long l) throws IOException {
        Integer i = known("l" + l);
        if(i != null) return i.intValue();
        pool.writeByte(5);
        pool.writeLong(l);
        return added("l" + l, 2);
    }

    /** a field (tag 9), method (10) or method of an interface (11) */
    private int member(int tag, String c, String n, String d) throws IOException {
        String key = tag + c + "." + n + " " + d;
        Integer i = known(key);
        if(i != null) return i.intValue();
        int a = named(7, c), b;
        i = known("n" + n + " " + d);
        if(i != null) b = i.intValue();
        else {
            int x = utf(n), y = utf(d);
            pool.writeByte(12);
            pool.writeShort(x);
            pool.writeShort(y);
            b = added("n" + n + " " + d, 1);
        }
        pool.writeByte(tag);
        pool.writeShort(a);
        pool.writeShort(b);
        return added(key, 1);
    }

    private void op(int opcode) throws IOException {
        code.writeByte(opcode);
    }

    private void op(int opcode, int index) throws IOException {
        code.writeByte(opcode);
        code.writeShort(index);
    }

    private void push(int n) throws IOException {
        if(n <= 5) op(3 + n);           // iconst
        else if(n < 128) {
            op(16);                     // bipush
            code.writeByte(n);
        }
        else op(17, n);                 // sipush
    }

    private void string(String s) throws IOException {
        op(19, named(8, s));            // ldc_w
    }

    private void local(int opcode, int n) throws IOException {
        if(n > 255) op(196);            // wide
        op(opcode);
        if(n > 255) code.writeShort(n);
        else code.writeByte(n);
    }

    private void newCode() {
        codeBytes = new ByteArrayOutputStream();
        code = new DataOutputStream(codeBytes);
    }

    /** The class object of a type */
    private void type(Class c) throws IOException {
        int p = primitive(c);
        if(p >= 0) op(178, member(9, internal(BOXES[p]), "TYPE", "Ljava/lang/Class;"));
        else {
            string(c.getName());
            op(184, member(10, "java/lang/Class", "forName", "(Ljava/lang/String;)Ljava/lang/Class;"));
        }
    }

    /** handlers: start, end, handler and class for each */
    private void method(DataOutputStream out, int flags, String n, String d, int stack, int locals, int[] handlers, List exceptions) throws IOException {
        byte[] c = codeBytes.toByteArray();
        if(c.length > 65535) throw new IllegalStateException("too many methods");
        out.writeShort(flags);
        out.writeShort(utf(n));
        out.writeShort(utf(d));
        out.writeShort(exceptions == null || exceptions.isEmpty() ? 1 : 2);
        out.writeShort(utf("Code"));
        out.writeInt(12 + c.length + 2 * handlers.length);
        out.writeShort(stack);
        out.writeShort(locals);
        out.writeInt(c.length);
        out.write(c);
        out.writeShort(handlers.length / 4);
        for(int i = 0; i < handlers.length; i++) out.writeShort(handlers[i]);
        out.writeShort(0);
        if(exceptions != null && !exceptions.isEmpty()) {
            out.writeShort(utf("Exceptions"));
            out.writeInt(2 + 2 * exceptions.size());
            out.writeShort(exceptions.size());
            for(int i = 0; i < exceptions.size(); i++) out.writeShort(named(7, internal((Class)exceptions.get(i))));
        }
    }

    private void call(DataOutputStream out, String me, Entry e) throws IOException {
        Method m = e.method;
        Class[] p = m.getParameterTypes();
        Class result = m.getReturnType();
        newCode();
        op(42);                                         // this
        op(180, member(9, me, "ref", "L" + REMOTE_REF + ";"));
        op(42);
        op(178, member(9, me, e.field, METHOD));
        int locals = 1;
        if(p.length == 0) op(1);                        // null
        else {
            push(p.length);
            op(189, named(7, "java/lang/Object"));      // anewarray
            for(int i = 0; i < p.length; i++) {
                int k = primitive(p[i]);
                op(89);                                 // dup
                push(i);
                if(k < 0) local(25, locals++);          // aload
                else {
                    String box = internal(BOXES[k]);
                    op(187, named(7, box));             // new
                    op(89);
                    local(21 + KINDS[k], locals);
                    locals += k == 5 || k == 7 ? 2 : 1;
                    op(183, member(10, box, "<init>", "(" + descriptor(p[i]) + ")V"));
                }
                op(83);                                 // aastore
            }
        }
        op(20, number(Marshal.hash(m)));                // ldc2_w
        op(185, member(11, REMOTE_REF, "invoke", "(Ljava/rmi/Remote;" + METHOD + "[Ljava/lang/Object;J)Ljava/lang/Object;"));
        code.writeShort(6 << 8);
        if(result == Void.TYPE) {
            op(87);                                     // pop
            op(177);                                    // return
        }
        else {
            int k = primitive(result);
            if(k < 0) {
                op(192, named(7, result.isArray() ? descriptor(result) : internal(result)));    // checkcast
                op(176);
            }
            else {
                String box = internal(BOXES[k]);
                op(192, named(7, box));
                op(182, member(10, box, result.getName() + "Value", "()" + descriptor(result)));
                op(172 + KINDS[k]);
            }
        }
        int end = code.size();
        op(191);                                        // athrow
        List l = rethrown(e);
        boolean all = takesAll(l);
        int[] h = new int[4 * l.size() + (all ? 0 : 4)];
        for(int i = 0; i < h.length; i += 4) {
            h[i + 1] = h[i + 2] = end;
            if(i < 4 * l.size()) h[i + 3] = named(7, internal((Class)l.get(i / 4)));
        }
        if(!all) {
            h[h.length - 2] = code.size();
            h[h.length - 1] = named(7, "java/lang/Exception");
            int x = locals++;
            local(58, x);                               // astore
            op(187, named(7, "java/rmi/UnexpectedException"));
            op(89);
            string("undeclared checked exception");
            local(25, x);
            op(183, member(10, "java/rmi/UnexpectedException", "<init>", "(Ljava/lang/String;Ljava/lang/Exception;)V"));
            op(191);
        }
        method(out, Modifier.PUBLIC, m.getName(), Marshal.descriptor(m), 12, locals, h, e.exceptions);
    }

    private byte[] classFile() throws IOException {
        String me = name.replace('.', '/');
        ByteArrayOutputStream bytes = new ByteArrayOutputStream();
        DataOutputStream out = new DataOutputStream(bytes);
        out.writeShort(Modifier.PUBLIC | Modifier.FINAL | 0x20);
        out.writeShort(named(7, me));
        out.writeShort(named(7, "java/rmi/server/RemoteStub"));
        out.writeShort(interfaces.length);
        for(int i = 0; i < interfaces.length; i++) out.writeShort(named(7, internal(interfaces[i])));

        out.writeShort(entries.length + 1);
        out.writeShort(Modifier.PRIVATE | Modifier.STATIC | Modifier.FINAL);
        out.writeShort(utf("serialVersionUID"));
        out.writeShort(utf("J"));
        out.writeShort(1);
        out.writeShort(utf("ConstantValue"));
        out.writeInt(2);
        out.writeShort(number(2));
        for(int i = 0; i < entries.length; i++) {
            out.writeShort(Modifier.PRIVATE | Modifier.STATIC);
            out.writeShort(utf(entries[i].field));
            out.writeShort(utf(METHOD));
            out.writeShort(0);
        }

        out.writeShort(entries.length + (entries.length > 0 ? 2 : 1));
        newCode();
        op(42);
        op(43);
        op(183, member(10, "java/rmi/server/RemoteStub", "<init>", "(L" + REMOTE_REF + ";)V"));
        op(177);
        method(out, Modifier.PUBLIC, "<init>", "(L" + REMOTE_REF + ";)V", 2, 2, new int[0], null);
        if(entries.length > 0) {
            newCode();
            for(int i = 0; i < entries.length; i++) {
                Method m = entries[i].method;
                Class[] p = m.getParameterTypes();
                type(m.getDeclaringClass());
                string(m.getName());
                push(p.length);
                op(189, named(7, "java/lang/Class"));
                for(int k = 0; k < p.length; k++) {
                    op(89);
                    push(k);
                    type(p[k]);
                    op(83);
                }
                op(182, member(10, "java/lang/Class", "getMethod", "(Ljava/lang/String;[Ljava/lang/Class;)" + METHOD));
                op(179, member(9, me, entries[i].field, METHOD));
            }
            op(177);
            int end = code.size();
            String[] bad = {"java/lang/NoSuchMethodException", "java/lang/NoSuchMethodError", "java/lang/ClassNotFoundException", "java/lang/NoClassDefFoundError"};
            int[] h = new int[8];
            for(int i = 0; i < 2; i++) {
                h[4 * i + 1] = end;
                h[4 * i + 2] = code.size();
                h[4 * i + 3] = named(7, bad[2 * i]);
                op(182, member(10, bad[2 * i], "getMessage", "()Ljava/lang/String;"));
                op(75);                                 // astore_0
                op(187, named(7, bad[2 * i + 1]));
                op(89);
                op(42);
                op(183, member(10, bad[2 * i + 1], "<init>", "(Ljava/lang/String;)V"));
                op(191);
            }
            method(out, Modifier.STATIC, "<clinit>", "()V", 6, 1, h, null);
        }
        for(int i = 0; i < entries.length; i++) call(out, me, entries[i]);
        out.writeShort(0);

        ByteArrayOutputStream file = new ByteArrayOutputStream();
        DataOutputStream f = new DataOutputStream(file);
        f.writeInt(0xCAFEBABE);
        f.writeInt(48);
        f.writeShort(poolCount);
        poolBytes.writeTo(f);
        bytes.writeTo(f);
        return file.toByteArray();
    }

    // ----- the source, for -keep -----

    private static String source(Class c) {
        if(c.isArray()) return source(c.getComponentType()) + "[]";
        return c.getName().replace('$', '.');
    }

    private static String list(Class[] c) {
        StringBuffer s = new StringBuffer();
        for(int i = 0; i < c.length; i++) s.append(i == 0 ? "" : ", ").append(source(c[i]));
        return s.toString();
    }

    private void writeSource(PrintWriter p) {
        int dot = name.lastIndexOf('.');
        p.println("// Stub class made by rmic, do not edit.");
        p.println();
        if(dot > 0) {
            p.println("package " + name.substring(0, dot) + ";");
            p.println();
        }
        p.println("public final class " + name.substring(dot + 1) + " extends java.rmi.server.RemoteStub");
        p.println("    implements " + list(interfaces));
        p.println("{");
        p.println("    private static final long serialVersionUID = 2;");
        p.println();
        for(int i = 0; i < entries.length; i++) p.println("    private static java.lang.reflect.Method " + entries[i].field + ";");
        if(entries.length > 0) {
            p.println();
            p.println("    static {");
            p.println("        try {");
            for(int i = 0; i < entries.length; i++) {
                Class[] c = entries[i].method.getParameterTypes();
                p.print("            " + entries[i].field + " = " + source(entries[i].method.getDeclaringClass()) + ".class.getMethod(\""
                    + entries[i].method.getName() + "\", new Class[] {");
                for(int k = 0; k < c.length; k++) p.print((k == 0 ? "" : ", ") + source(c[k]) + ".class");
                p.println("});");
            }
            p.println("        }");
            p.println("        catch(NoSuchMethodException e) {");
            p.println("            throw new NoSuchMethodError(e.getMessage());");
            p.println("        }");
            p.println("    }");
        }
        p.println();
        p.println("    public " + name.substring(dot + 1) + "(java.rmi.server.RemoteRef ref) {");
        p.println("        super(ref);");
        p.println("    }");
        for(int i = 0; i < entries.length; i++) {
            Method m = entries[i].method;
            Class[] c = m.getParameterTypes();
            Class result = m.getReturnType();
            p.println();
            p.print("    public " + source(result) + " " + m.getName() + "(");
            for(int k = 0; k < c.length; k++) p.print((k == 0 ? "" : ", ") + source(c[k]) + " p" + (k + 1));
            p.println(")");
            p.println("        throws " + list((Class[])entries[i].exceptions.toArray(new Class[0])));
            p.println("    {");
            p.println("        try {");
            StringBuffer s = new StringBuffer("ref.invoke(this, " + entries[i].field + ", ");
            if(c.length == 0) s.append("null");
            else {
                s.append("new Object[] {");
                for(int k = 0; k < c.length; k++) {
                    int b = primitive(c[k]);
                    s.append(k == 0 ? "" : ", ");
                    if(b < 0) s.append("p" + (k + 1));
                    else s.append("new " + BOXES[b].getName() + "(p" + (k + 1) + ")");
                }
                s.append("}");
            }
            s.append(", " + Marshal.hash(m) + "L)");
            int b = primitive(result);
            if(result == Void.TYPE) p.println("            " + s + ";");
            else if(b < 0) p.println("            return (" + source(result) + ")" + s + ";");
            else p.println("            return ((" + BOXES[b].getName() + ")" + s + ")." + result.getName() + "Value();");
            p.println("        }");
            List l = rethrown(entries[i]);
            for(int k = 0; k < l.size(); k++) {
                p.println("        catch(" + source((Class)l.get(k)) + " e) {");
                p.println("            throw e;");
                p.println("        }");
            }
            if(!takesAll(l)) {
                p.println("        catch(Exception e) {");
                p.println("            throw new java.rmi.UnexpectedException(\"undeclared checked exception\", e);");
                p.println("        }");
            }
            p.println("    }");
        }
        p.println("}");
    }

    // ----- the command -----

    private static final String USAGE =
        "Usage: rmic [options] <class names>\n" +
        "where options include:\n" +
        "  -classpath, -cp <path>    where to find the classes: drawers, JAR and ZIP\n" +
        "                            files, divided by \",\" (default: the CLASSPATH\n" +
        "                            variable, else the current drawer)\n" +
        "  -d <drawer>               where to put the stubs (default: current drawer)\n" +
        "  -keep, -keepgenerated     write the source of the stubs, too\n" +
        "  -v1.2                     stubs for Java 1.2 and later (always so)\n" +
        "  -verbose                  show which files are written\n" +
        "  -help                     show this text\n" +
        "The classes must have been compiled before. Programs for Java 5 and later,\n" +
        "and for JAmiga, need no stubs if they call exportObject(object, port).";

    private static void fail(String s) {
        System.err.println("rmic: " + s);
        System.exit(10);
    }

    public static void main(String[] args) {
        String path = null, dir = null;
        boolean keep = false, verbose = false;
        ArrayList names = new ArrayList();
        for(int i = 0; i < args.length; i++) {
            String a = args[i];
            if(a.equals("-classpath") || a.equals("-cp") || a.equals("-d") || a.equals("-bootclasspath") || a.equals("-extdirs")) {
                if(++i == args.length) fail("a value is missing after " + a);
                if(a.equals("-d")) dir = args[i];
                else if(a.equals("-classpath") || a.equals("-cp")) path = args[i];
                else System.err.println("rmic: " + a + " is ignored");
            }
            else if(a.equals("-keep") || a.equals("-keepgenerated")) keep = true;
            else if(a.equals("-verbose")) verbose = true;
            else if(a.equals("-help") || a.equals("-?")) {
                System.out.println(USAGE);
                return;
            }
            else if(a.equals("-v1.1") || a.equals("-vcompat")) System.err.println("rmic: " + a + ": there are no skeletons for Java 1.1, only stubs for 1.2 and later");
            else if(a.equals("-v1.2") || a.equals("-nowarn") || a.equals("-g") || a.equals("-depend") || a.equals("-always") || a.startsWith("-J")) ;
            else if(a.startsWith("-")) fail("unknown option (see rmic -help): " + a);
            else names.add(a);
        }
        if(names.isEmpty()) {
            System.err.println(USAGE);
            System.exit(10);
        }
        try {
            ClassLoader loader = Rmic.class.getClassLoader();
            if(loader == null || path != null) {
                if(path == null) path = ".";
                StringTokenizer t = new StringTokenizer(path, ",;");
                URL[] urls = new URL[t.countTokens()];
                for(int i = 0; i < urls.length; i++) urls[i] = new File(t.nextToken()).toURL();
                loader = new URLClassLoader(urls);
            }
            boolean bad = false;
            for(int i = 0; i < names.size(); i++) {
                try {
                    make((String)names.get(i), loader, dir, keep, verbose);
                }
                catch(Problem e) {
                    System.err.println("rmic: " + e.getMessage());
                    bad = true;
                }
            }
            if(bad) System.exit(10);
        }
        catch(IOException e) {
            fail(e.toString());
        }
    }

    private static void make(String name, ClassLoader loader, String dir, boolean keep, boolean verbose) throws IOException, Problem {
        Rmic r;
        try {
            r = new Rmic(find(name, loader));
        }
        catch(NoClassDefFoundError e) {
            throw new Problem("a class that " + name + " needs is missing: " + e.getMessage());
        }
        File f = new File((dir == null ? "" : dir + File.separator) + r.name.replace('.', File.separatorChar) + ".class");
        File parent = f.getParentFile();
        if(parent != null && !parent.isDirectory()) {
            if(dir != null && !new File(dir).isDirectory()) throw new Problem("the drawer does not exist: " + dir);
            if(!parent.mkdirs()) throw new Problem("cannot make the drawer " + parent);
        }
        if(keep) {
            File s = new File(f.getPath().substring(0, f.getPath().length() - 5) + "java");
            PrintWriter p = new PrintWriter(new BufferedWriter(new OutputStreamWriter(new FileOutputStream(s))));
            r.writeSource(p);
            p.close();
            if(p.checkError()) throw new IOException("cannot write " + s);
            if(verbose) System.out.println("[wrote " + s + "]");
        }
        byte[] b = r.classFile();
        FileOutputStream out = new FileOutputStream(f);
        try {
            out.write(b);
        }
        finally {
            out.close();
        }
        if(verbose) System.out.println("[wrote " + f + "]");
    }

    /** Also takes a.b.Outer.Inner for the nested class a.b.Outer$Inner */
    private static Class find(String name, ClassLoader loader) throws Problem {
        String n = name;
        for(;;) {
            try {
                return Class.forName(n, false, loader);
            }
            catch(ClassNotFoundException e) {
                int i = n.lastIndexOf('.');
                if(i < 0) throw new Problem("class not found: " + name);
                n = n.substring(0, i) + "$" + n.substring(i + 1);
            }
        }
    }
}
