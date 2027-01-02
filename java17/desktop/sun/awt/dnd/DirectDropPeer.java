/*
 * File:    java17/desktop/sun/awt/dnd/DirectDropPeer.java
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

package sun.awt.dnd;

import java.awt.Component;

/**
 * Tells a DropTarget what happens over it at once, and not with an event that
 * goes through the queue and the window. In this package, as only that can
 * make these events.
 */
public abstract class DirectDropPeer extends SunDropTargetContextPeer {
    /**
     * In the dispatch thread.
     *
     * @param id one of SunDropTargetEvent
     * @param x  the place in the component
     * @return the action that the target takes now
     */
    protected final int tell(Component c, int id, int x, int y, int action, int actions, long[] formats) {
        EventDispatcher d = new EventDispatcher(this, action, actions, formats, 1, !DISPATCH_SYNC);
        new SunDropTargetEvent(c, id, x, y, d).dispatch();
        return d.getReturnValue();
    }
}
