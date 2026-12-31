/*
 * File:    java17/desktop/sun/java2d/loops/AmigaPaths.java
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

package sun.java2d.loops;

import java.awt.geom.Path2D;
import sun.java2d.SunGraphics2D;
import sun.java2d.SurfaceData;

/**
 * Lines and areas of any shape without smooth edges. ProcessPath finds the
 * parts, they are drawn by the native loops for lines and rectangles (those
 * of GeneralRenderer set each pixel in Java).
 */
final class AmigaPaths {
    private AmigaPaths() {
    }

    /** Called by the native registerNativeLoops(). */
    static void register() {
        SurfaceType[] types = { SurfaceType.AnyByte, SurfaceType.AnyShort, SurfaceType.AnyInt, SurfaceType.Any3Byte, SurfaceType.Any4Byte };
        GraphicsPrimitive[] loops = new GraphicsPrimitive[2 * types.length];
        for (int i = 0; i < types.length; i++) {
            loops[2 * i] = new Draw(types[i]);
            loops[2 * i + 1] = new Fill(types[i]);
        }
        GraphicsPrimitiveMgr.register(loops);
    }

    private static final class Parts extends ProcessPath.DrawHandler {
        private final SunGraphics2D graphics;
        private final SurfaceData surface;
        private final FillRect rect;
        private final DrawLine line;
        // Rows of the same width are collected
        private int x, y, width, height;

        Parts(SunGraphics2D graphics, SurfaceData surface, SurfaceType type) {
            super(graphics.getCompClip().getLoX(), graphics.getCompClip().getLoY(), graphics.getCompClip().getHiX(),
                    graphics.getCompClip().getHiY(), graphics.strokeHint);
            this.graphics = graphics;
            this.surface = surface;
            rect = FillRect.locate(SurfaceType.AnyColor, CompositeType.SrcNoEa, type);
            line = DrawLine.locate(SurfaceType.AnyColor, CompositeType.SrcNoEa, type);
        }

        private void add(int x, int y, int width) {
            if (height > 0 && x == this.x && y == this.y + height && width == this.width) {
                height++;
                return;
            }
            finish();
            this.x = x;
            this.y = y;
            this.width = width;
            height = 1;
        }

        void finish() {
            if (height > 0) rect.FillRect(graphics, surface, x, y, width, height);
            height = 0;
        }

        @Override
        public void drawLine(int x1, int y1, int x2, int y2) {
            line.DrawLine(graphics, surface, x1, y1, x2, y2);
        }

        @Override
        public void drawPixel(int x, int y) {
            add(x, y, 1);
        }

        @Override
        public void drawScanline(int x1, int x2, int y) {
            add(x1, y, x2 + 1 - x1);
        }
    }

    private static final class Draw extends DrawPath {
        private final SurfaceType type;

        Draw(SurfaceType type) {
            super(SurfaceType.AnyColor, CompositeType.SrcNoEa, type);
            this.type = type;
        }

        @Override
        public void DrawPath(SunGraphics2D graphics, SurfaceData surface, int dx, int dy, Path2D.Float path) {
            Parts parts = new Parts(graphics, surface, type);
            ProcessPath.drawPath(parts, path, dx, dy);
            parts.finish();
        }
    }

    private static final class Fill extends FillPath {
        private final SurfaceType type;

        Fill(SurfaceType type) {
            super(SurfaceType.AnyColor, CompositeType.SrcNoEa, type);
            this.type = type;
        }

        @Override
        public void FillPath(SunGraphics2D graphics, SurfaceData surface, int dx, int dy, Path2D.Float path) {
            Parts parts = new Parts(graphics, surface, type);
            ProcessPath.fillPath(parts, path, dx, dy);
            parts.finish();
        }
    }
}
