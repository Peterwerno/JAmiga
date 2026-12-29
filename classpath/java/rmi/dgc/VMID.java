/*
 * VMID.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package java.rmi.dgc;

import java.io.Serializable;
import java.rmi.server.UID;
import java.util.Arrays;

/** A name for a VM that no other VM has. */
public final class VMID implements Serializable {
    private static final long serialVersionUID = -538642295484486218L;

    private static final byte[] here = random();

    private byte[] addr;
    private UID uid;

    public VMID() {
        addr = here;
        uid = new UID();
    }

    private static byte[] random() {
        long n = System.currentTimeMillis() * 0x5DEECE66DL ^ new Object().hashCode() * 0x9E3779B97F4A7C15L ^ Runtime.getRuntime().freeMemory();
        byte[] b = new byte[8];
        for(int i = 0; i < 8; i++) b[i] = (byte)(n >> 8 * i);
        return b;
    }

    /** @deprecated */
    public static boolean isUnique() {
        return true;
    }

    public int hashCode() {
        return uid.hashCode();
    }

    public boolean equals(Object obj) {
        return obj instanceof VMID && uid.equals(((VMID)obj).uid) && Arrays.equals(addr, ((VMID)obj).addr);
    }

    public String toString() {
        StringBuffer s = new StringBuffer();
        if(addr != null) for(int i = 0; i < addr.length; i++) s.append(Integer.toHexString(addr[i] >> 4 & 15)).append(Integer.toHexString(addr[i] & 15));
        return s.append(':').append(uid).toString();
    }
}
