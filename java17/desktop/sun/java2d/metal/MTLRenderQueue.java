/*
 * File:    java17/desktop/sun/java2d/metal/MTLRenderQueue.java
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

package sun.java2d.metal;

import sun.java2d.pipe.RenderQueue;

/** Commands for a graphics card (sun.lwawt asks for this class): there are none, everything is drawn at once. */
public final class MTLRenderQueue extends RenderQueue {
    private static final MTLRenderQueue INSTANCE = new MTLRenderQueue();

    private MTLRenderQueue() {
    }

    public static MTLRenderQueue getInstance() {
        return INSTANCE;
    }

    @Override
    public void flushNow() {
    }

    @Override
    public void flushAndInvokeNow(Runnable task) {
        task.run();
    }
}
