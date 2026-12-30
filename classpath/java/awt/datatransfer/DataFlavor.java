/*
 * DataFlavor.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package java.awt.datatransfer;

import java.io.*;
import java.nio.ByteBuffer;
import java.nio.CharBuffer;

/**
 * The kind of some data that programs exchange (clipboard, drag and drop): a
 * MIME type and the Java class in which one gets it.
 */
public class DataFlavor implements Externalizable, Cloneable {
    private static final long serialVersionUID = 8367026044764648243L;

    public static final String javaSerializedObjectMimeType = "application/x-java-serialized-object";
    public static final String javaJVMLocalObjectMimeType = "application/x-java-jvm-local-objectref";
    public static final String javaRemoteObjectMimeType = "application/x-java-remote-object";

    public static final DataFlavor stringFlavor = new DataFlavor(String.class, "Unicode String");
    public static final DataFlavor imageFlavor = new DataFlavor("image/x-java-image; class=java.awt.Image", "Image");
    /** @deprecated (its data is a Reader, not what it promises) */
    public static final DataFlavor plainTextFlavor =
        new DataFlavor("text/plain; charset=unicode; class=java.io.InputStream", "Plain Text");
    public static final DataFlavor javaFileListFlavor = new DataFlavor("application/x-java-file-list; class=java.util.List", null);

    private MimeType mimeType;
    private Class representationClass;
    private String humanPresentableName;

    /** Only for readExternal() */
    public DataFlavor() {
    }

    public DataFlavor(Class representationClass, String humanPresentableName) {
        if(representationClass == null) throw new NullPointerException("representationClass");
        try {
            mimeType = new MimeType(javaSerializedObjectMimeType);
        }
        catch(MimeTypeParseException e) {}
        mimeType.setParameter("class", representationClass.getName());
        this.representationClass = representationClass;
        this.humanPresentableName = humanPresentableName != null ? humanPresentableName : javaSerializedObjectMimeType;
    }

    public DataFlavor(String mimeType, String humanPresentableName) {
        if(mimeType == null) throw new NullPointerException("mimeType");
        try {
            init(mimeType, humanPresentableName, getClass().getClassLoader());
        }
        catch(ClassNotFoundException e) {
            throw new IllegalArgumentException("can't find specified class: " + e.getMessage());
        }
    }

    public DataFlavor(String mimeType, String humanPresentableName, ClassLoader classLoader) throws ClassNotFoundException {
        if(mimeType == null) throw new NullPointerException("mimeType");
        init(mimeType, humanPresentableName, classLoader);
    }

    public DataFlavor(String mimeType) throws ClassNotFoundException {
        if(mimeType == null) throw new NullPointerException("mimeType");
        init(mimeType, null, getClass().getClassLoader());
    }

    private void init(String type, String name, ClassLoader loader) throws ClassNotFoundException {
        try {
            mimeType = new MimeType(type);
        }
        catch(MimeTypeParseException e) {
            throw new IllegalArgumentException("failed to parse:" + type);
        }
        String c = mimeType.getParameter("class");
        if(c != null) representationClass = tryToLoadClass(c, loader);
        else if(mimeType.getBaseType().equals(javaSerializedObjectMimeType))
            throw new IllegalArgumentException("no representation class specified for:" + type);
        else representationClass = InputStream.class;
        mimeType.setParameter("class", representationClass.getName());
        if(name == null) name = mimeType.getParameter("humanPresentableName");
        mimeType.removeParameter("humanPresentableName");
        humanPresentableName = name != null ? name : mimeType.getBaseType();
    }

    protected static final Class tryToLoadClass(String className, ClassLoader fallback) throws ClassNotFoundException {
        ClassLoader[] all = { ClassLoader.getSystemClassLoader(), Thread.currentThread().getContextClassLoader(), fallback };
        for(int i = 0; i < all.length; i++) {
            if(all[i] == null) continue;
            try {
                Class c = Class.forName(className, true, all[i]);
                if(!c.isPrimitive()) return c;
            }
            catch(ClassNotFoundException e) {}
        }
        Class c = Class.forName(className);
        if(c.isPrimitive()) throw new ClassNotFoundException(className);
        return c;
    }

    /* ----- what it is ----- */

    public String getMimeType() {
        return mimeType == null ? null : mimeType.toString();
    }

    public Class getRepresentationClass() {
        return representationClass;
    }

    public String getHumanPresentableName() {
        return humanPresentableName;
    }

    public void setHumanPresentableName(String name) {
        humanPresentableName = name;
    }

    public String getPrimaryType() {
        return mimeType == null ? null : mimeType.getPrimaryType();
    }

    public String getSubType() {
        return mimeType == null ? null : mimeType.getSubType();
    }

    public String getParameter(String paramName) {
        if(paramName.equals("humanPresentableName")) return humanPresentableName;
        return mimeType == null ? null : mimeType.getParameter(paramName);
    }

    public boolean isMimeTypeEqual(String type) {
        if(type == null) throw new NullPointerException("mimeType");
        if(mimeType == null) return false;
        try {
            return mimeType.match(new MimeType(type));
        }
        catch(MimeTypeParseException e) {
            return false;
        }
    }

    public final boolean isMimeTypeEqual(DataFlavor f) {
        return mimeType == null ? f.mimeType == null : mimeType.match(f.mimeType);
    }

    public boolean isMimeTypeSerializedObject() {
        return isMimeTypeEqual(javaSerializedObjectMimeType);
    }

    public final Class getDefaultRepresentationClass() {
        return InputStream.class;
    }

    public final String getDefaultRepresentationClassAsString() {
        return getDefaultRepresentationClass().getName();
    }

    private boolean is(Class c) {
        return representationClass != null && c.isAssignableFrom(representationClass);
    }

    public boolean isRepresentationClassInputStream() {
        return is(InputStream.class);
    }

    public boolean isRepresentationClassReader() {
        return is(Reader.class);
    }

    public boolean isRepresentationClassCharBuffer() {
        return is(CharBuffer.class);
    }

    public boolean isRepresentationClassByteBuffer() {
        return is(ByteBuffer.class);
    }

    public boolean isRepresentationClassSerializable() {
        return is(Serializable.class);
    }

    public boolean isRepresentationClassRemote() {
        try {
            return is(Class.forName("java.rmi.Remote"));        // (in extra.zip)
        }
        catch(ClassNotFoundException e) {
            return false;
        }
    }

    public boolean isFlavorSerializedObjectType() {
        return isRepresentationClassSerializable() && isMimeTypeEqual(javaSerializedObjectMimeType);
    }

    public boolean isFlavorRemoteObjectType() {
        return isMimeTypeEqual(javaRemoteObjectMimeType) && isRepresentationClassSerializable() && isRepresentationClassRemote();
    }

    public boolean isFlavorJavaFileListType() {
        return mimeType != null && representationClass != null && is(java.util.List.class) &&
               mimeType.match(javaFileListFlavor.mimeType);
    }

    /* ----- text ----- */

    /** Characters, so there is no need for a charset */
    private boolean characters() {
        return is(Reader.class) || representationClass == String.class || is(CharBuffer.class) || representationClass == char[].class;
    }

    private boolean bytes() {
        return is(InputStream.class) || is(ByteBuffer.class) || representationClass == byte[].class;
    }

    public boolean isFlavorTextType() {
        if(mimeType == null || representationClass == null) return false;
        if(representationClass == String.class && isMimeTypeSerializedObject()) return true;
        return "text".equals(getPrimaryType()) && (characters() || bytes());
    }

    /** One name for each charset */
    private static String charset(String s) {
        if(s == null) s = System.getProperty("file.encoding", "ISO-8859-1");
        s = s.toLowerCase(java.util.Locale.ENGLISH);
        if(s.equals("unicode") || s.equals("utf16")) return "utf-16";
        if(s.equals("utf8")) return "utf-8";
        if(s.equals("ascii") || s.equals("ansi_x3.4-1968")) return "us-ascii";
        if(s.equals("latin1") || s.equals("8859_1") || s.equals("iso8859-1")) return "iso-8859-1";
        return s.startsWith("iso8859_") ? "iso-8859-" + s.substring(8) : s;
    }

    public static final DataFlavor getTextPlainUnicodeFlavor() {
        return new DataFlavor("text/plain; charset=unicode; class=java.io.InputStream", "Plain Text");
    }

    /** The one from which one gets the characters most easily, null: no text */
    public static final DataFlavor selectBestTextFlavor(DataFlavor[] availableFlavors) {
        if(availableFlavors == null) return null;
        DataFlavor best = null;
        int points = 0;
        for(int i = 0; i < availableFlavors.length; i++) {
            DataFlavor f = availableFlavors[i];
            if(f == null || !f.isFlavorTextType()) continue;
            int p = f.is(Reader.class) ? 6 : f.representationClass == String.class ? 5 : f.characters() ? 4 :
                    f.getParameter("charset") == null ? 1 : charset(f.getParameter("charset")).startsWith("utf-") ? 3 : 2;
            if(p <= points) continue;
            best = f;
            points = p;
        }
        return best;
    }

    public Reader getReaderForText(Transferable transferable) throws UnsupportedFlavorException, IOException {
        Object o = transferable.getTransferData(this);
        if(o == null) throw new IllegalArgumentException("getTransferData() returned null");
        if(o instanceof Reader) return (Reader)o;
        if(o instanceof String) return new StringReader((String)o);
        if(o instanceof char[]) return new CharArrayReader((char[])o);
        if(o instanceof CharBuffer) {
            CharBuffer b = (CharBuffer)o;
            char[] c = new char[b.remaining()];
            b.get(c);
            return new CharArrayReader(c);
        }
        InputStream in;
        if(o instanceof InputStream) in = (InputStream)o;
        else if(o instanceof byte[]) in = new ByteArrayInputStream((byte[])o);
        else if(o instanceof ByteBuffer) {
            ByteBuffer b = (ByteBuffer)o;
            byte[] c = new byte[b.remaining()];
            b.get(c);
            in = new ByteArrayInputStream(c);
        }
        else throw new IllegalArgumentException("transfer data is not Reader, String, CharBuffer, char array, InputStream, " +
                                                "ByteBuffer, or byte array");
        String charset = getParameter("charset");
        return charset == null ? new InputStreamReader(in) : new InputStreamReader(in, charset(charset));
    }

    /* ----- comparing ----- */

    public boolean equals(Object o) {
        return o instanceof DataFlavor && equals((DataFlavor)o);
    }

    public boolean equals(DataFlavor f) {
        if(f == null) return false;
        if(this == f) return true;
        if(representationClass != f.representationClass) return false;
        if(mimeType == null || f.mimeType == null) return mimeType == f.mimeType;
        if(!mimeType.match(f.mimeType)) return false;
        return !"text".equals(getPrimaryType()) || characters() ||
               charset(getParameter("charset")).equals(charset(f.getParameter("charset")));
    }

    /** @deprecated */
    public boolean equals(String s) {
        return s != null && mimeType != null && isMimeTypeEqual(s);
    }

    /** (without the subtype, which may be a *) */
    public int hashCode() {
        return (representationClass == null ? 0 : representationClass.hashCode()) +
               (mimeType == null ? 0 : mimeType.getPrimaryType().hashCode());
    }

    public boolean match(DataFlavor that) {
        return equals(that);
    }

    protected String normalizeMimeTypeParameter(String name, String value) {
        return value;
    }

    protected String normalizeMimeType(String type) {
        return type;
    }

    public Object clone() throws CloneNotSupportedException {
        DataFlavor f = (DataFlavor)super.clone();
        if(mimeType != null) f.mimeType = (MimeType)mimeType.clone();
        return f;
    }

    public String toString() {
        String s = getClass().getName() + "[mimetype=" + (mimeType == null ? null : mimeType.getBaseType()) +
                   ";representationclass=" + (representationClass == null ? null : representationClass.getName());
        if(isFlavorTextType() && bytes()) s += ";charset=" + getParameter("charset");
        return s + "]";
    }

    public synchronized void writeExternal(ObjectOutput os) throws IOException {
        if(mimeType != null) mimeType.setParameter("humanPresentableName", humanPresentableName);
        os.writeObject(mimeType);
        if(mimeType != null) mimeType.removeParameter("humanPresentableName");
        os.writeObject(representationClass);
    }

    public synchronized void readExternal(ObjectInput is) throws IOException, ClassNotFoundException {
        mimeType = (MimeType)is.readObject();
        if(mimeType != null) {
            humanPresentableName = mimeType.getParameter("humanPresentableName");
            mimeType.removeParameter("humanPresentableName");
        }
        try {
            representationClass = (Class)is.readObject();
        }
        catch(OptionalDataException e) {
            if(!e.eof || e.length != 0) throw e;        // (older than Java 1.4)
            if(mimeType != null) representationClass = tryToLoadClass(mimeType.getParameter("class"), getClass().getClassLoader());
        }
    }
}
