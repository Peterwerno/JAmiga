/*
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
 */
package de.jamiga.print;

import java.awt.print.PrinterAbortException;
import java.awt.print.PrinterException;
import java.io.IOException;
import java.io.OutputStream;

/**
 * A printer that is set up on the Amiga (javaprint.library, printer.device).
 * One thread has to do everything but abort().
 */
final class Device {
    /** What open() finds out */
    static final int ROWHOOK = 0, XDPI = 1, YDPI = 2, WIDTH = 3, HEIGHT = 4, CLASS = 5, COLORS = 6, ROWS = 7,
        PAPER = 8, LINES = 9, LEFT = 10, TOP = 11, WHOLE = 12, MEMORY = 13;
    private static final int SIZE = 14;

    private static final int NO_MEMORY = -1, NOT_THERE = -2, CANCELLED = -3, CLOSED = -4;
    static final int DONE = -10;
    /** printer.device does not know this command */
    private static final int UNKNOWN_COMMAND = -203;

    static {
        System.loadLibrary("javaprint");
    }

    private static native int open(int unit, int[] info);
    private static native int port(byte[] device, int unit, int flags);
    private static native byte[] name(int number);
    private static native int write(int number, byte[] data, int length, boolean raw);
    private static native int begin(int number, int width, int height, int columns, int rows, int room, boolean last);
    private static native int next(int number, int[] rows, int first, int count, int width);
    private static native int strip(int number, int[] rows, int width, int count, int columns, boolean more, boolean again);
    private static native void abort(int number);
    private static native void close(int number);

    final int[] info = new int[SIZE];
    private final int number;
    /** The name of the driver */
    final String name;

    Device(int unit) throws PrinterException {
        number = check(open(unit, info));
        // To try on a new system what an old one gets
        if("strips".equals(System.getProperty("de.jamiga.print"))) info[ROWHOOK] = 0;
        String s = "";
        try {
            s = new String(name(number), "ISO-8859-1");
        }
        catch(IOException e) {
        }
        name = s;
    }

    /**
     * For a printer that understands PostScript: only what we write goes to
     * its port. printer.device would write commands of its driver around it.
     */
    Device(Printers p) throws PrinterException {
        name = p.driver;
        byte[] b = new byte[p.port.length()];
        for(int i = 0; i < b.length; i++) b[i] = (byte)p.port.charAt(i);
        number = check(port(b, p.portUnit, p.portFlags));
    }

    static PrinterException error(int code) {
        String s;
        switch(code) {
            case CANCELLED:
            case -101:
                return new PrinterAbortException("Printing was cancelled");
            case NO_MEMORY:
            case -106:
            case -107:
                s = "Not enough memory to print";
                break;
            case NOT_THERE:
                s = "The printer cannot be opened";
                break;
            case CLOSED:
                s = "The printer was closed";
                break;
            case -102:
                s = "This printer driver can only print text";
                break;
            case -109:
                s = "The printer settings are damaged";
                break;
            case -206:
                s = "Another program is printing";
                break;
            default:
                s = code <= -200 ? "Error of the printer: " + (200 + code) : "Error of printer.device: " + (-100 - code);
        }
        return new PrinterException(s);
    }

    private static int check(int result) throws PrinterException {
        if(result < 0 && result != DONE) throw error(result);
        return result;
    }

    boolean isGraphic() {
        return (info[CLASS] & 1) != 0 && info[XDPI] > 0 && info[YDPI] > 0;
    }

    /** @param raw as it is; otherwise printer.device translates ANSI codes */
    void write(byte[] data, int length, boolean raw) throws PrinterException {
        check(write(number, data, length, raw));
    }

    /** Draws the rows from first on into the array, and returns how many */
    interface Rows {
        int[] draw(int first, int count) throws PrinterException;
    }

    /**
     * Prints a page
     *
     * @param width of the rows, height: how many
     * @param columns width in dots of the printer, rows the height
     */
    void page(Rows source, int width, int height, int columns, int rows, int band) throws PrinterException {
        if(info[ROWHOOK] != 0) {
            int y = begin(number, width, height, columns, rows, width * band, true), first = 0, count = 0;
            if(y >= 0) {
                int[] data = null;
                boolean done = false;
                try {
                    while((y = next(number, data, first, count, width)) >= 0) {
                        first = y;
                        count = Math.min(band, Math.max(1, height - y));
                        data = source.draw(first, count);
                    }
                    done = true;
                }
                finally {
                    // The program has thrown something: printer.device waits for nothing more
                    if(!done) {
                        abort(number);
                        while(next(number, null, 0, 0, 0) >= 0);
                    }
                }
            }
            if(y != UNKNOWN_COMMAND) {
                check(y);
                return;
            }
            info[ROWHOOK] = 0;
        }
        for(int y = 0; y < height; y += band) {
            int count = Math.min(band, height - y);
            check(strip(number, source.draw(y, count), width, count, columns, y + count < height, y > 0));
        }
    }

    /** From any thread */
    void abort() {
        abort(number);
    }

    void close() {
        close(number);
    }

    /** What is written goes to the printer as it is */
    OutputStream stream() {
        return new OutputStream() {
            private final byte[] buffer = new byte[4096];
            private int used;

            public void write(int b) throws IOException {
                buffer[used++] = (byte)b;
                if(used == buffer.length) flush();
            }

            public void write(byte[] b, int from, int length) throws IOException {
                while(length > 0) {
                    int n = Math.min(length, buffer.length - used);
                    System.arraycopy(b, from, buffer, used, n);
                    used += n;
                    from += n;
                    length -= n;
                    if(used == buffer.length) flush();
                }
            }

            public void flush() throws IOException {
                int n = used;
                used = 0;
                if(n > 0) try {
                    Device.this.write(buffer, n, true);
                }
                catch(PrinterException e) {
                    throw new DeviceError(e);
                }
            }
        };
    }

    /** Goes through what can only throw an IOException */
    static final class DeviceError extends IOException {
        final PrinterException error;

        DeviceError(PrinterException e) {
            super(e.getMessage());
            error = e;
        }
    }
}
