/*
 * MimeType.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package java.awt.datatransfer;

import java.io.Externalizable;
import java.io.IOException;
import java.io.ObjectInput;
import java.io.ObjectOutput;
import java.util.ArrayList;

/**
 * The kind of some data, with parameters: text/plain; charset=utf-8
 * (as in the JDK, for serialized objects)
 */
class MimeType implements Externalizable, Cloneable {
    static final long serialVersionUID = -6568722458793895906L;

    private String primary, sub;
    /** Names and values in turn */
    private ArrayList parameters = new ArrayList(4);

    public MimeType() {
    }

    MimeType(String s) throws MimeTypeParseException {
        parse(s);
    }

    String getPrimaryType() {
        return primary;
    }

    String getSubType() {
        return sub;
    }

    String getBaseType() {
        return primary + "/" + sub;
    }

    private int index(String name) {
        for(int i = 0; i < parameters.size(); i += 2)
            if(parameters.get(i).equals(name)) return i;
        return -1;
    }

    String getParameter(String name) {
        int i = index(name.trim().toLowerCase(java.util.Locale.ENGLISH));
        return i < 0 ? null : (String)parameters.get(i + 1);
    }

    void setParameter(String name, String value) {
        name = name.trim().toLowerCase(java.util.Locale.ENGLISH);
        int i = index(name);
        if(i >= 0) parameters.set(i + 1, value);
        else {
            parameters.add(name);
            parameters.add(value);
        }
    }

    void removeParameter(String name) {
        int i = index(name.trim().toLowerCase(java.util.Locale.ENGLISH));
        if(i < 0) return;
        parameters.remove(i);
        parameters.remove(i);
    }

    /** Compares without the parameters */
    boolean match(MimeType t) {
        return t != null && primary.equals(t.primary) && (sub.equals("*") || t.sub.equals("*") || sub.equals(t.sub));
    }

    private static boolean token(char c) {
        return c > 32 && c < 127 && "()<>@,;:\\\"/[]?=".indexOf(c) < 0;
    }

    private static String token(String s) throws MimeTypeParseException {
        s = s.trim();
        boolean ok = s.length() > 0;
        for(int i = 0; i < s.length(); i++) ok &= token(s.charAt(i));
        if(!ok) throw new MimeTypeParseException("Not a MIME type: " + s);
        return s.toLowerCase(java.util.Locale.ENGLISH);
    }

    private void parse(String s) throws MimeTypeParseException {
        int slash = s.indexOf('/'), end = s.indexOf(';');
        if(end < 0) end = s.length();
        if(slash < 0 || slash > end) throw new MimeTypeParseException("Unable to find a sub type.");
        primary = token(s.substring(0, slash));
        sub = token(s.substring(slash + 1, end));
        int i = end, n = s.length();
        while(i < n) {
            i++;                                // the semicolon
            int is = s.indexOf('=', i);
            if(is < 0) {
                if(s.substring(i).trim().length() == 0) return;
                throw new MimeTypeParseException("Couldn't find the '=' that separates a parameter name from its value.");
            }
            String name = token(s.substring(i, is));
            i = is + 1;
            while(i < n && s.charAt(i) <= 32) i++;
            StringBuffer value = new StringBuffer();
            if(i < n && s.charAt(i) == '"') {
                for(i++; i < n && s.charAt(i) != '"'; i++) {
                    if(s.charAt(i) == '\\' && i + 1 < n) i++;
                    value.append(s.charAt(i));
                }
                if(i == n) throw new MimeTypeParseException("Encountered unterminated quoted parameter value.");
                i++;
            }
            else {
                while(i < n && token(s.charAt(i))) value.append(s.charAt(i++));
                if(value.length() == 0) throw new MimeTypeParseException("Couldn't find a value for parameter named " + name);
            }
            setParameter(name, value.toString());
            while(i < n && s.charAt(i) <= 32) i++;
            if(i < n && s.charAt(i) != ';') throw new MimeTypeParseException("More characters encountered in input than expected.");
        }
    }

    public String toString() {
        StringBuffer b = new StringBuffer(getBaseType());
        for(int i = 0; i < parameters.size(); i += 2) {
            String value = (String)parameters.get(i + 1);
            b.append("; ").append(parameters.get(i)).append('=');
            boolean plain = value.length() > 0;
            for(int j = 0; j < value.length(); j++) plain &= token(value.charAt(j));
            if(plain) {
                b.append(value);
                continue;
            }
            b.append('"');
            for(int j = 0; j < value.length(); j++) {
                char c = value.charAt(j);
                if(c == '"' || c == '\\') b.append('\\');
                b.append(c);
            }
            b.append('"');
        }
        return b.toString();
    }

    public Object clone() {
        try {
            MimeType t = (MimeType)super.clone();
            t.parameters = (ArrayList)parameters.clone();
            return t;
        }
        catch(CloneNotSupportedException e) {
            return null;
        }
    }

    public void writeExternal(ObjectOutput out) throws IOException {
        out.writeUTF(toString());
    }

    public void readExternal(ObjectInput in) throws IOException {
        try {
            parse(in.readUTF());
        }
        catch(MimeTypeParseException e) {
            throw new IOException(e.toString());
        }
    }
}
