/*
 * IntuiGraphicsEnvironment.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.intuition.peer;

import java.awt.*;
import java.awt.geom.AffineTransform;
import java.awt.image.*;
import java.util.Locale;
import java.util.Vector;
import de.jamiga.intuition.BitMap;
import de.jamiga.intuition.Screen;

/**
 * The fonts and the screen: there is only the one that windows open on
 */
final class IntuiGraphicsEnvironment extends GraphicsEnvironment {
    private static IntuiGraphicsEnvironment instance;
    private static final String[] LOGICAL = { "Dialog", "DialogInput", "Monospaced", "SansSerif", "Serif" };

    private final Device device = new Device();
    private final Configuration configuration = new Configuration();
    private String[] families;

    private IntuiGraphicsEnvironment() {}

    static synchronized IntuiGraphicsEnvironment get() {
        if(instance == null) instance = new IntuiGraphicsEnvironment();
        return instance;
    }

    GraphicsConfiguration getConfiguration() {
        return configuration;
    }

    public GraphicsDevice[] getScreenDevices() {
        return new GraphicsDevice[] { device };
    }

    public GraphicsDevice getDefaultScreenDevice() {
        return device;
    }

    public Graphics2D createGraphics(BufferedImage image) {
        return BufferedPicture.of(image).createGraphics();
    }

    public java.awt.Font[] getAllFonts() {
        String[] names = getAvailableFontFamilyNames();
        java.awt.Font[] f = new java.awt.Font[names.length];
        for(int i = 0; i < f.length; i++) f[i] = new java.awt.Font(names[i], java.awt.Font.PLAIN, 1);
        return f;
    }

    /** The fonts of Java and those in FONTS: */
    public synchronized String[] getAvailableFontFamilyNames() {
        if(families == null) {
            Vector v = new Vector();
            for(int i = 0; i < LOGICAL.length; i++) v.addElement(LOGICAL[i]);
            de.jamiga.intuition.Font[] f = de.jamiga.intuition.Font.getAvailableFonts();
            for(int i = 0; f != null && i < f.length; i++) {
                String s = f[i].getName();
                if(s.toLowerCase(java.util.Locale.ENGLISH).endsWith(".font")) s = s.substring(0, s.length() - 5);
                if((f[i].getStyle() & de.jamiga.intuition.Font.FONT_STYLE_COLORFONT) == 0 && !v.contains(s)) v.addElement(s);
            }
            families = new String[v.size()];
            v.copyInto(families);
            java.util.Arrays.sort(families, String.CASE_INSENSITIVE_ORDER);
        }
        return (String[])families.clone();
    }

    public String[] getAvailableFontFamilyNames(Locale l) {
        return getAvailableFontFamilyNames();
    }

    private final class Device extends GraphicsDevice {
        public int getType() {
            return TYPE_RASTER_SCREEN;
        }

        public String getIDstring() {
            return "Workbench";
        }

        public GraphicsConfiguration[] getConfigurations() {
            return new GraphicsConfiguration[] { configuration };
        }

        public GraphicsConfiguration getDefaultConfiguration() {
            return configuration;
        }

        public DisplayMode[] getDisplayModes() {
            return new DisplayMode[] { getDisplayMode() };
        }

        /** A window as large as the screen will do, see ci/buffers.py */
        public boolean isFullScreenSupported() {
            return false;
        }

        public DisplayMode getDisplayMode() {
            return new DisplayMode(Screen.workbenchScreen.getWidth(), Screen.workbenchScreen.getHeight(), BitMap.depth(),
                                   DisplayMode.REFRESH_RATE_UNKNOWN);
        }
    }

    private final class Configuration extends GraphicsConfiguration {
        public GraphicsDevice getDevice() {
            return device;
        }

        public BufferedImage createCompatibleImage(int w, int h) {
            return new BufferedImage(w, h, BufferedImage.TYPE_INT_RGB);
        }

        public BufferedImage createCompatibleImage(int w, int h, int transparency) {
            return new BufferedImage(w, h, transparency == Transparency.OPAQUE ? BufferedImage.TYPE_INT_RGB : BufferedImage.TYPE_INT_ARGB);
        }

        public VolatileImage createCompatibleVolatileImage(int w, int h) {
            return new IntuiVolatileImage(w, h, null, null);
        }

        public VolatileImage createCompatibleVolatileImage(int w, int h, ImageCapabilities caps) {
            return createCompatibleVolatileImage(w, h);
        }

        /** The blitter copies images */
        public ImageCapabilities getImageCapabilities() {
            return new ImageCapabilities(true);
        }

        /** Pages cannot be flipped, only copied */
        public BufferCapabilities getBufferCapabilities() {
            return new BufferCapabilities(getImageCapabilities(), getImageCapabilities(), null);
        }

        public ColorModel getColorModel() {
            return Toolkit.getDefaultToolkit().getColorModel();
        }

        public ColorModel getColorModel(int transparency) {
            return transparency == Transparency.OPAQUE ? getColorModel() : ColorModel.getRGBdefault();
        }

        public AffineTransform getDefaultTransform() {
            return new AffineTransform();
        }

        public AffineTransform getNormalizingTransform() {
            return new AffineTransform();
        }

        public Rectangle getBounds() {
            return new Rectangle(0, 0, Screen.workbenchScreen.getWidth(), Screen.workbenchScreen.getHeight());
        }
    }
}
