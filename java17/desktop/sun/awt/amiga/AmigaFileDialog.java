/*
 * File:    java17/desktop/sun/awt/amiga/AmigaFileDialog.java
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

package sun.awt.amiga;

import java.awt.AWTEvent;
import java.awt.BufferCapabilities;
import java.awt.Color;
import java.awt.Component;
import java.awt.Cursor;
import java.awt.Dialog;
import java.awt.Dimension;
import java.awt.FileDialog;
import java.awt.Font;
import java.awt.FontMetrics;
import java.awt.Graphics;
import java.awt.GraphicsConfiguration;
import java.awt.Image;
import java.awt.Insets;
import java.awt.Point;
import java.awt.Window;
import java.awt.event.FocusEvent;
import java.awt.event.PaintEvent;
import java.awt.image.ColorModel;
import java.awt.image.VolatileImage;
import java.awt.peer.ComponentPeer;
import java.awt.peer.ContainerPeer;
import java.awt.peer.FileDialogPeer;
import java.io.File;
import java.io.FilenameFilter;
import java.util.List;
import sun.awt.AWTAccessor;
import sun.java2d.pipe.Region;

/** java.awt.FileDialog: the file requester of the system. */
final class AmigaFileDialog implements FileDialogPeer {
    private final FileDialog target;

    AmigaFileDialog(FileDialog target) {
        this.target = target;
    }

    /** As AmigaDOS writes it: Java has a / in front of the volume. With no path it is the current directory. */
    private static String amigaPath(String path) {
        path = new File(path == null ? "" : path).getAbsolutePath();
        return path.startsWith("/") && path.indexOf(':') > 0 ? path.substring(1) : path;
    }

    private void ask() {
        Window owner = target.getOwner();
        long window = 0;
        String title = target.getTitle(), file = target.getFile();
        byte[] answer = Intuition.requestFile(window, AmigaWindow.text(title == null ? "" : title), AmigaWindow.text(amigaPath(target.getDirectory())),
                AmigaWindow.text(file == null ? "" : file), target.getMode() == FileDialog.SAVE);
        String directory = null, name = null;
        if (answer != null) {
            String path = new String(answer, AmigaWindow.charset());
            int i = Math.max(path.lastIndexOf('/'), path.lastIndexOf(':')) + 1;
            name = path.substring(i);
            directory = new File((path.indexOf(':') > 0 ? "/" : "") + path.substring(0, i)).getAbsolutePath();
            if (!directory.endsWith(File.separator) && !directory.endsWith(":")) directory += File.separator;
        }
        AWTAccessor.FileDialogAccessor accessor = AWTAccessor.getFileDialogAccessor();
        accessor.setDirectory(target, directory);
        accessor.setFile(target, name);
        accessor.setFiles(target, name == null ? new File[0] : new File[] { new File(directory, name) });
        target.setVisible(false);
        if (owner != null) owner.toFront();
    }

    @Override
    public void setVisible(boolean visible) {
        if (!visible) return;
        // setVisible() of the dialog waits until it is hidden again
        new Thread(null, this::ask, "FileDialog", 0, false).start();
    }

    @Override
    public void setFile(String file) {
    }

    @Override
    public void setDirectory(String directory) {
    }

    @Override
    public void setFilenameFilter(FilenameFilter filter) {
    }

    // ---- Everything else a window could be asked ----

    @Override
    public void setTitle(String title) {
    }

    @Override
    public void setResizable(boolean resizable) {
    }

    @Override
    public void blockWindows(List<Window> windows) {
    }

    @Override
    public void toFront() {
    }

    @Override
    public void toBack() {
    }

    @Override
    public void updateAlwaysOnTopState() {
    }

    @Override
    public void updateFocusableWindowState() {
    }

    @Override
    public void setModalBlocked(Dialog blocker, boolean blocked) {
    }

    @Override
    public void updateMinimumSize() {
    }

    @Override
    public void updateIconImages() {
    }

    @Override
    public void setOpacity(float opacity) {
    }

    @Override
    public void setOpaque(boolean opaque) {
    }

    @Override
    public void updateWindow() {
    }

    @Override
    public void repositionSecurityWarning() {
    }

    @Override
    public Insets getInsets() {
        return new Insets(0, 0, 0, 0);
    }

    @Override
    public void beginValidate() {
    }

    @Override
    public void endValidate() {
    }

    @Override
    public void beginLayout() {
    }

    @Override
    public void endLayout() {
    }

    @Override
    public boolean isObscured() {
        return false;
    }

    @Override
    public boolean canDetermineObscurity() {
        return false;
    }

    @Override
    public void setEnabled(boolean enabled) {
    }

    @Override
    public void paint(Graphics g) {
    }

    @Override
    public void print(Graphics g) {
    }

    @Override
    public void setBounds(int x, int y, int width, int height, int op) {
    }

    @Override
    public void handleEvent(AWTEvent e) {
    }

    @Override
    public void coalescePaintEvent(PaintEvent e) {
    }

    @Override
    public Point getLocationOnScreen() {
        return new Point();
    }

    @Override
    public Dimension getPreferredSize() {
        return target.getSize();
    }

    @Override
    public Dimension getMinimumSize() {
        return target.getSize();
    }

    @Override
    public ColorModel getColorModel() {
        return ColorModel.getRGBdefault();
    }

    @Override
    public Graphics getGraphics() {
        return null;
    }

    @Override
    public FontMetrics getFontMetrics(Font font) {
        return sun.font.FontDesignMetrics.getMetrics(font);
    }

    @Override
    public void dispose() {
        sun.lwawt.LWToolkit.targetDisposedPeer(target, this);
    }

    @Override
    public void setForeground(Color c) {
    }

    @Override
    public void setBackground(Color c) {
    }

    @Override
    public void setFont(Font f) {
    }

    @Override
    public void updateCursorImmediately() {
    }

    @Override
    public boolean requestFocus(Component lightweightChild, boolean temporary, boolean focusedWindowChangeAllowed,
                                long time, FocusEvent.Cause cause) {
        return false;
    }

    @Override
    public boolean isFocusable() {
        return false;
    }

    @Override
    public Image createImage(int width, int height) {
        return null;
    }

    @Override
    public VolatileImage createVolatileImage(int width, int height) {
        return null;
    }

    @Override
    public GraphicsConfiguration getGraphicsConfiguration() {
        return null;
    }

    @Override
    public boolean handlesWheelScrolling() {
        return false;
    }

    @Override
    public void createBuffers(int buffers, BufferCapabilities caps) {
    }

    @Override
    public Image getBackBuffer() {
        return null;
    }

    @Override
    public void flip(int x1, int y1, int x2, int y2, BufferCapabilities.FlipContents action) {
    }

    @Override
    public void destroyBuffers() {
    }

    @Override
    public void reparent(ContainerPeer parent) {
    }

    @Override
    public boolean isReparentSupported() {
        return false;
    }

    @Override
    public void layout() {
    }

    @Override
    public void applyShape(Region shape) {
    }

    @Override
    public void setZOrder(ComponentPeer above) {
    }

    @Override
    public boolean updateGraphicsData(GraphicsConfiguration config) {
        return false;
    }
}
