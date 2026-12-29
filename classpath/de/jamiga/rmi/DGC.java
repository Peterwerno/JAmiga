/*
 * DGC.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.rmi;

import java.io.ObjectInput;
import java.io.ObjectOutput;
import java.rmi.dgc.Lease;
import java.rmi.dgc.VMID;
import java.rmi.server.ObjID;

/**
 * The distributed garbage collector. Each VM has an object with the number 2;
 * others tell it which objects they have references to (dirty) and which they
 * have no more (clean). A reference counts for ten minutes, so the other side
 * repeats it in time.
 */
final class DGC {
    static final ObjID ID = new ObjID(ObjID.DGC_ID);
    private static final long HASH = -669196253586618813L;
    private static final int CLEAN = 0;
    private static final int DIRTY = 1;

    static final long LEASE = Long.getLong("java.rmi.dgc.leaseValue", 600000).longValue();

    /** This VM */
    static final VMID VM = new VMID();

    private DGC() {
    }

    /** Server: answers a call */
    static void dispatch(Call call, int number, long hash) throws Exception {
        if(hash != HASH) throw new java.rmi.server.SkeletonMismatchException("interface hash mismatch");
        ObjectInput in = call.getInputStream();
        ObjID[] ids = (ObjID[])in.readObject();
        long sequence = in.readLong();
        if(number == DIRTY) {
            Lease lease = (Lease)in.readObject();
            long time = lease.getValue();
            if(time <= 0 || time > LEASE) time = LEASE;
            VMID vm = lease.getVMID();
            if(vm == null) vm = new VMID();
            Target.dirty(ids, sequence, vm, System.currentTimeMillis() + time);
            call.getResultStream(true).writeObject(new Lease(vm, time));
        }
        else if(number == CLEAN) {
            VMID vm = (VMID)in.readObject();
            Target.clean(ids, sequence, vm, in.readBoolean());
            call.getResultStream(true);
        }
        else throw new java.rmi.UnmarshalException("invalid method number");
    }

    /** Client: returns how long it counts (ms) */
    static long dirty(Channel channel, ObjID[] ids, long sequence) throws Exception {
        Call call = new Call(channel.open(), ID, DIRTY, HASH);
        try {
            ObjectOutput out = call.getOutputStream();
            out.writeObject(ids);
            out.writeLong(sequence);
            out.writeObject(new Lease(VM, LEASE));
            call.executeCall();
            long time = ((Lease)call.getInputStream().readObject()).getValue();
            call.releaseInputStream();
            return time;
        }
        catch(Exception e) {
            call.failed(e);
            throw e;
        }
        finally {
            call.done();
        }
    }

    static void clean(Channel channel, ObjID[] ids, long sequence, boolean strong) throws Exception {
        Call call = new Call(channel.open(), ID, CLEAN, HASH);
        try {
            ObjectOutput out = call.getOutputStream();
            out.writeObject(ids);
            out.writeLong(sequence);
            out.writeObject(VM);
            out.writeBoolean(strong);
            call.executeCall();
        }
        catch(Exception e) {
            call.failed(e);
            throw e;
        }
        finally {
            call.done();
        }
    }
}
