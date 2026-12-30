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

import java.awt.Shape;
import java.awt.geom.AffineTransform;
import java.awt.geom.NoninvertibleTransformException;
import java.awt.print.PageFormat;
import java.awt.print.PrinterException;
import java.io.IOException;

/** Where whole pages go: a printer or a file */
abstract class Target {
    /** A page that can draw itself, more than once */
    interface Drawing {
        /**
         * @param base from the points of the paper to what the output uses
         * @return false: there is no such page
         */
        boolean draw(Output out, AffineTransform base) throws PrinterException;
    }

    /** @return false: there is no such page */
    abstract boolean page(Drawing page, PageFormat format) throws PrinterException, IOException;

    /** After the last page */
    abstract void finish() throws PrinterException, IOException;

    /** Always at the end, after errors, too */
    void close() {
    }

    /** From any thread: stops as soon as possible */
    void abort() {
    }

    /** Pages of PDF and PostScript */
    static class ToFile extends Target {
        private final PageFile file;

        /** @param file a PDF shows pages that are wider than high as such, a printer needs the paper as it lies there */
        ToFile(PageFile file) {
            this.file = file;
        }

        boolean page(Drawing page, PageFormat format) throws PrinterException, IOException {
            Begin b;
            AffineTransform t = AffineTransform.getScaleInstance(PageFile.UNITS, PageFile.UNITS);
            if(file instanceof PdfFile) {
                b = new Begin(file, format.getWidth(), format.getHeight());
                try {
                    t.concatenate(new AffineTransform(format.getMatrix()).createInverse());
                }
                catch(NoninvertibleTransformException e) {
                }
            }
            else b = new Begin(file, format.getPaper().getWidth(), format.getPaper().getHeight());
            if(!page.draw(b, t) && !b.begun) return false;
            b.out();
            file.end();
            return true;
        }

        void finish() throws PrinterException, IOException {
            file.finish();
        }
    }

    /** Starts the page when something is drawn: only then it is sure that there is one */
    private static final class Begin extends Output {
        private final PageFile file;
        private final double width, height;
        boolean begun;

        Begin(PageFile file, double width, double height) {
            this.file = file;
            this.width = width;
            this.height = height;
        }

        Output out() {
            if(!begun) {
                begun = true;
                try {
                    file.begin(width, height);
                }
                catch(IOException e) {
                    if(file.error == null) file.error = e;
                }
            }
            return file;
        }

        void fill(Shape s, int argb, Shape[] clip) {
            out().fill(s, argb, clip);
        }

        void stroke(Shape s, float width, int cap, int join, float limit, float[] dash, float phase, int argb, Shape[] clip) {
            out().stroke(s, width, cap, join, limit, dash, phase, argb, clip);
        }

        void text(int font, String s, AffineTransform t, float[] x, int argb, Shape[] clip) {
            out().text(font, s, t, x, argb, clip);
        }

        void image(Picture p, AffineTransform t, Shape[] clip) {
            out().image(p, t, clip);
        }
    }

    /** Dots for a printer that knows nothing better */
    static final class ToPrinter extends Target {
        private final Device device;
        private final int limit;

        ToPrinter(Device device, int resolution) {
            this.device = device;
            limit = Math.max(36, resolution);
        }

        /** How many dots of the printer (one after the other) one of ours is */
        private static int factor(int dpi, int most) {
            return Math.max(1, (dpi + most - 1) / most);
        }

        boolean page(final Drawing page, PageFormat format) throws PrinterException {
            final int[] info = device.info;
            if(!device.isGraphic()) throw Device.error(-102);
            double inchX = info[Device.XDPI], inchY = info[Device.YDPI];
            double paperX = format.getPaper().getWidth() / 72, paperY = format.getPaper().getHeight() / 72;

            // The part of the paper that the printer can reach begins here.
            // When the driver does not tell, it is in the middle
            double widest = info[Device.WIDTH] > 0 ? info[Device.WIDTH] / inchX : paperX - 0.5;
            double highest = info[Device.HEIGHT] > 0 ? info[Device.HEIGHT] / inchY : paperY - 0.5;
            double left = info[Device.LEFT] >= 0 ? info[Device.LEFT] / 1000.0 : Math.min(0.25, Math.max(0, (paperX - widest) / 2));
            double top = info[Device.TOP] >= 0 ? info[Device.TOP] / 1000.0 : Math.min(0.5, Math.max(0, (paperY - highest) / 2));
            int columns = (int)(Math.min(widest, paperX - left) * inchX), rows = (int)(Math.min(highest, paperY - top) * inchY);
            if(columns < 1 || rows < 1) throw Device.error(-104);

            int most = limit, memory = info[Device.MEMORY];
            if(info[Device.WHOLE] != 0) {
                double fits = Math.sqrt(memory * 0.7 / 6 / (columns / inchX * (rows / inchY)));
                most = Math.max(36, Math.min(most, (int)fits));
            }
            int fx = factor(info[Device.XDPI], most), fy = factor(info[Device.YDPI], most);
            final int width = Math.max(1, columns / fx), height = Math.max(1, rows / fy);
            columns = width * fx;
            rows = height * fy;
            final AffineTransform base = new AffineTransform(inchX / fx / 72, 0, 0, inchY / fy / 72, -left * inchX / fx, -top * inchY / fy);

            // What is drawn, to have it for each band
            final Recording list = new Recording(Math.max(100000, memory / 16));
            if(!page.draw(list, base)) return false;

            int band = Math.max(8, Math.min(64, Math.min(memory / 32, 131072) / width));
            if(info[Device.ROWHOOK] == 0) {
                // A strip is as high as the head of the printer, or several times that
                int head = Math.max(1, info[Device.ROWS]);
                band = Math.max(1, band / head) * head;
            }
            final Raster raster = new Raster(width, band);
            device.page(new Device.Rows() {
                public int[] draw(int first, int count) throws PrinterException {
                    raster.start(first, count);
                    if(!list.isFull()) list.play(raster);
                    else page.draw(raster, base);
                    return raster.pixels;
                }
            }, width, height, columns, rows, band);
            return true;
        }

        void finish() {
        }

        void abort() {
            device.abort();
        }

        void close() {
            device.close();
        }
    }

    /** A printer that understands PostScript */
    static final class ToPostScript extends ToFile {
        private final Device device;

        ToPostScript(Device device, String title) {
            super(new PostScriptFile(device.stream(), title));
            this.device = device;
        }

        void abort() {
            device.abort();
        }

        void close() {
            device.close();
        }
    }
}
