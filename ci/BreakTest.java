/*
 * File:    ci/BreakTest.java
 * Project: JAmiga
 *
 * Copyright (C) 2026 Peter Werno
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, see
 * <https://www.gnu.org/licenses/>.
 *
 * Peter Werno <pwerno@gmx.de>
 *
 */


import java.io.FileOutputStream;
import java.net.ServerSocket;
import java.net.Socket;

/**
 * Programs that only Ctrl-C or System.exit() ends. Needs real processes: runs
 * in FS-UAE, started by tools/BreakRun.c, which sends the CTRL-C when the
 * file named in the second argument is there.
 *
 *   java BreakTest mode [readyfile]
 *
 * Without the file: press Ctrl-C in the Shell.
 */
public class BreakTest {
    static String ready;
    static volatile int counter;
    static volatile boolean stop;
    static final Object lock = new Object();

    static void ready() {
        System.out.println(ready == null ? "ready, Ctrl-C ends this" : "ready");
        if (ready == null) return;
        try { new FileOutputStream(ready).close(); }
        catch (Exception e) { System.out.println("ERROR: " + e); }
    }

    static int add(int n) { return n + 1; }
    static int fib(int n) { return n < 2 ? n : fib(n - 1) + fib(n - 2); }

    static class Busy extends Thread {
        final boolean locked;
        Busy(boolean daemon, boolean locked) { setDaemon(daemon); this.locked = locked; }
        public void run() {
            if (locked) synchronized (lock) { spin(); }
            else spin();
        }
        void spin() { counter = 1; for (;;) counter += 2; }
    }

    static class Sleeper extends Thread {
        public void run() {
            synchronized (lock) {
                counter = 1;
                for (;;) try { sleep(100000); } catch (InterruptedException e) { System.out.println("interrupted"); }
            }
        }
    }

    /* The console sends CTRL-C to the process that has used it last */
    static class Printer extends Thread {
        Printer() { super("Printer"); }
        public void run() {
            System.out.println("printed by a thread");
            counter = 1;
            for (;;) try { sleep(100000); } catch (InterruptedException e) { System.out.println("interrupted"); }
        }
    }

    static class Acceptor extends Thread {
        public void run() {
            try { new ServerSocket(0).accept(); }
            catch (Exception e) { System.out.println("ERROR: " + e); }
        }
    }

    static class Exit extends Thread {
        public void run() {
            try { sleep(1000); } catch (InterruptedException e) { }
            System.exit(3);
        }
    }

    static class Hook extends Thread {
        final Thread main;
        Hook(Thread main) { this.main = main; }
        public void run() {
            System.out.println("hook starts");
            stop = true;
            try {
                if (main != null) main.join();
                else sleep(300);
            }
            catch (InterruptedException e) { System.out.println("ERROR: " + e); }
            System.out.println("hook ends");
        }
    }

    static void hook(Thread main) { Runtime.getRuntime().addShutdownHook(new Hook(main)); }

    public static void main(String[] args) throws Exception {
        String mode = args[0];
        if (args.length > 1) ready = args[1];
        int n = 0;

        // the loops below run as native code
        for (int i = 0; i < 100; i++) n = add(n) + fib(5);

        if (mode.equals("loop")) { ready(); for (;;) ; }
        if (mode.equals("calls")) { ready(); for (;;) n = add(n); }
        if (mode.equals("fib")) { ready(); fib(80); }
        if (mode.equals("catch")) {
            ready();
            for (;;) try { n = add(n); if (n % 100 == 0) throw new Exception(); } catch (Throwable t) { }
        }
        if (mode.equals("print")) { ready(); for (;;) System.out.print("."); }
        if (mode.equals("sleep")) { ready(); Thread.sleep(1000000); }
        if (mode.equals("wait")) { ready(); synchronized (lock) { lock.wait(); } }
        if (mode.equals("waittime")) { ready(); synchronized (lock) { lock.wait(1000000); } }
        if (mode.equals("read")) { ready(); n = System.in.read(); System.out.println("read " + n); return; }
        if (mode.equals("line")) {
            ready();
            System.out.println("read " + new java.io.BufferedReader(new java.io.InputStreamReader(System.in)).readLine());
            return;
        }
        if (mode.equals("locked") || mode.equals("lockedbusy")) {
            if (mode.equals("locked")) new Sleeper().start();
            else new Busy(false, true).start();
            while (counter == 0) Thread.sleep(50);
            ready();
            synchronized (lock) { System.out.println("ERROR: has the lock"); }
        }
        if (mode.equals("printer")) {
            ready();
            new Printer().start();
            synchronized (lock) { lock.wait(); }
        }
        // waiting for the network (needs a TCP/IP stack)
        if (mode.equals("accept")) { ServerSocket s = new ServerSocket(0); ready(); s.accept(); }
        // java.nio: only the first two work without one
        if (mode.equals("select")) { java.nio.channels.Selector s = java.nio.channels.Selector.open(); ready(); s.select(); System.out.println("ERROR: ends"); }
        if (mode.equals("pipe")) { java.nio.channels.Pipe p = java.nio.channels.Pipe.open(); ready(); p.source().read(java.nio.ByteBuffer.allocate(1)); }
        if (mode.equals("selectnet")) {
            java.nio.channels.Selector s = java.nio.channels.Selector.open();
            java.nio.channels.ServerSocketChannel c = java.nio.channels.ServerSocketChannel.open();
            c.socket().bind(null);
            c.configureBlocking(false);
            c.register(s, 16);
            ready();
            s.select();
            System.out.println("ERROR: ends");
        }
        if (mode.equals("socket")) {
            ServerSocket s = new ServerSocket(0);
            Socket a = new Socket("127.0.0.1", s.getLocalPort());
            ready();
            a.getInputStream().read();
        }
        if (mode.equals("acceptthread")) { new Acceptor().start(); ready(); return; }
        if (mode.equals("acceptexit")) { new Acceptor().start(); Thread.sleep(1000); System.exit(4); }
        if (mode.equals("thread")) { new Busy(false, false).start(); ready(); return; }
        // these end without a Ctrl-C
        if (mode.equals("daemon")) { new Busy(true, false).start(); return; }
        if (mode.equals("exit")) { new Exit().start(); for (;;) ; }
        if (mode.equals("hookend")) { hook(null); System.out.println("main ends"); return; }
        // shutdown hooks
        if (mode.equals("hooksleep")) { hook(null); ready(); Thread.sleep(1000000); }
        if (mode.equals("hookwait")) { hook(null); ready(); synchronized (lock) { lock.wait(); } }
        if (mode.equals("hookmain")) {
            hook(Thread.currentThread());
            ready();
            while (!stop) n = add(n);
            System.out.println("main ends");
            return;
        }
        if (mode.equals("hookloop")) { hook(Thread.currentThread()); ready(); for (;;) ; }
        System.out.println("ERROR: not stopped");
    }
}
