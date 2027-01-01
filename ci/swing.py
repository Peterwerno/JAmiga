#!/usr/bin/env python3
"""Adds Swing to an unpacked and patched GNU Classpath 0.12.

Classpath 0.12 has an early, unfinished Swing. That of 0.92 is the last one
that was written for Java 1.4 and works; it is taken from there, together
with the layout managers, and fitted to the AWT of 0.12 (which JAmiga keeps:
its core and its AWT are tuned for a 68000).

Usage: ci/swing.py <classpath-0.12 dir> <classpath-0.92 dir>
Called by ci/classpath.sh.
"""
import os
import re
import shutil
import sys

CP, NEW = sys.argv[1], sys.argv[2]


def read(name):
    # newline='': do not touch line ends
    return open(os.path.join(CP, name), encoding='latin-1', newline='').read()


def write(name, s):
    open(os.path.join(CP, name), 'w', encoding='latin-1', newline='').write(s)


def patch(name, reps):
    """Replaces texts that must occur exactly once (or n times: third item)"""
    s = read(name)
    for r in reps:
        n = r[2] if len(r) > 2 else 1
        assert s.count(r[0]) == n, (name, s.count(r[0]), r[0])
        s = s.replace(r[0], r[1])
    write(name, s)


def end_of(name, code):
    """Adds members at the end of the (last) class of a file"""
    s = read(name)
    i = s.rindex('}')
    write(name, s[:i] + code + s[i:])


# ----- what comes from Classpath 0.92 -----

for d in ('javax/swing', 'javax/accessibility', 'gnu/javax/swing'):
    shutil.rmtree(os.path.join(CP, d), ignore_errors=True)
    shutil.copytree(os.path.join(NEW, d), os.path.join(CP, d))
for f in ('gnu/classpath/NotImplementedException.java',
          'java/awt/BorderLayout.java', 'java/awt/CardLayout.java',
          'java/awt/FlowLayout.java', 'java/awt/GridLayout.java',
          'java/awt/GridBagLayout.java', 'java/awt/GridBagConstraints.java',
          'java/awt/GridBagLayoutInfo.java',
          # createStrokedShape()
          'java/awt/BasicStroke.java', 'gnu/java/awt/java2d/Segment.java',
          'gnu/java/awt/java2d/LineSegment.java', 'gnu/java/awt/java2d/QuadSegment.java',
          'gnu/java/awt/java2d/CubicSegment.java',
          'java/awt/geom/Area.java',
          # filters for pictures
          'java/awt/image/AffineTransformOp.java', 'java/awt/image/BandCombineOp.java',
          'java/awt/image/ConvolveOp.java', 'java/awt/image/Kernel.java',
          'java/awt/image/LookupOp.java', 'java/awt/image/RescaleOp.java'):
    os.makedirs(os.path.join(CP, os.path.dirname(f)), exist_ok=True)
    shutil.copy(os.path.join(NEW, f), os.path.join(CP, f))
# Skins from files (Synth) are not finished in 0.92
shutil.rmtree(os.path.join(CP, 'javax/swing/plaf/synth'))

# UTF-8 there, ISO 8859-1 here; and what the core of 0.12 does not have
for top in ('javax/swing', 'javax/accessibility', 'gnu/javax/swing'):
    for d, _, files in os.walk(os.path.join(CP, top)):
        for f in files:
            if not f.endswith('.java'):
                continue
            p = os.path.join(d, f)
            s = open(p, encoding='utf-8').read()
            s = s.replace('StringBuilder', 'StringBuffer')
            s = s.replace('import gnu.classpath.SystemProperties;\n', '')
            s = s.replace('SystemProperties.getProperty', 'System.getProperty')
            open(p, 'w', encoding='latin-1', errors='replace').write(s)

patch('javax/swing/text/Utilities.java', [
    ('text.codePointAt(i)', 'text.charAt(i)', 2),
    ('int cp;', 'char cp;', 2),
])
patch('javax/swing/text/DefaultEditorKit.java', [
    ('int cp = event.getActionCommand().codePointAt(0);',
     'char cp = event.getActionCommand().charAt(0);'),
])
patch('javax/swing/plaf/basic/BasicOptionPaneUI.java', [
    ('msg.toString().contains("\\n")', 'msg.toString().indexOf(\'\\n\') >= 0'),
    ('remainder.contains("\\n")', 'remainder.indexOf(\'\\n\') >= 0'),
])
patch('javax/swing/plaf/basic/BasicHTML.java', [
    ('(s != null) && s.contains("<") && s.contains(">")', 'de.jamiga.swing.HtmlText.is(s)'),
])
patch('javax/swing/Timer.java', [
    ('new java.util.Timer("swing.Timer",\n\t\t\t\t\t\t\t     true)', 'new java.util.Timer(true)'),
])
patch('javax/swing/plaf/metal/MetalFileChooserUI.java', [
    ('import java.sql.Date;', 'import java.util.Date;'),
])

# No javax.sound: the look and feel has no sounds
s = read('javax/swing/plaf/basic/BasicLookAndFeel.java')
s = re.sub(r'import javax\.sound\.sampled\.\w+;\n', '', s)
a = s.index('          InputStream stream = getClass().getResourceAsStream(name);')
b = s.index('  static final long serialVersionUID', a)
s = s[:a] + '        }\n    }\n  }\n\n' + s[b:]
write('javax/swing/plaf/basic/BasicLookAndFeel.java', s)

# ----- what Swing needs of the AWT -----

s = read('java/awt/Container.java')


def cut(s, start, end):
    """Removes the text from start up to (not including) end"""
    assert s.count(start) == 1, start
    a = s.index(start)
    b = s.index(end, a)
    return s[:a] + s[b:]


# Listeners of a container were kept in a second list that nobody told
# about changes
s = cut(s, '  transient PropertyChangeSupport changeSupport;', '\n')
s = cut(s, '  public void addPropertyChangeListener (PropertyChangeListener listener)',
        '  public void addPropertyChangeListener (String name,')
s = cut(s, '  public void addPropertyChangeListener (String name,', '  // Hidden helper methods.')
assert 'changeSupport' not in s
# The one of 0.12 needed Swing and lost most events; see
# classpath/java/awt/LightweightDispatcher.java
s = s[:s.index('/**\n * There is a helper class implied from stack traces called')]
s = s.replace('import javax.swing.SwingUtilities;\n', '')
write('java/awt/Container.java', s)

patch('java/awt/Container.java', [
    ("""    if (orientation == null)
      throw new NullPointerException ();
  }
""", """    if (orientation == null)
      throw new NullPointerException ();
    setComponentOrientation (orientation);
    for (int i = 0; i < ncomponents; i++)
      {
        if (component[i] instanceof Container)
          ((Container) component[i]).applyComponentOrientation (orientation);
        else
          component[i].setComponentOrientation (orientation);
      }
  }

  /** The place of a component in this container, 0 is on top (JDK 1.5) */
  public final int getComponentZOrder (Component comp)
  {
    synchronized (getTreeLock ())
      {
        for (int i = 0; i < ncomponents; i++)
          if (component[i] == comp)
            return i;
        return -1;
      }
  }

  /** Moves a component of this container to another place (JDK 1.5) */
  public final void setComponentZOrder (Component comp, int index)
  {
    synchronized (getTreeLock ())
      {
        int old = getComponentZOrder (comp);
        if (old < 0 || index < 0 || index >= ncomponents)
          throw new IllegalArgumentException ();
        if (old == index)
          return;
        if (old < index)
          System.arraycopy (component, old + 1, component, old, index - old);
        else
          System.arraycopy (component, index, component, index + 1, old - index);
        component[index] = comp;
      }
  }
"""),
    # Events of lightweight components: addNotify() below asks for them
    ("""            if (comp.isLightweight ())
	      {
		enableEventsImpl (comp.eventMask);
		if (!isLightweight ())
		  enableEventsImpl (AWTEvent.PAINT_EVENT_MASK);
	      }
""", ''),
    ("""            if (component[i].isLightweight ())
	      {

                // If we're not lightweight, and we just got a lightweight
                // child, we need a lightweight dispatcher to feed it events.
                if (! this.isLightweight()) 
                  {
                    if (dispatcher == null)
                      dispatcher = new LightweightDispatcher (this);
                  }	
	  

		enableEventsImpl(component[i].eventMask);
		if (peer != null && !isLightweight ())
		  enableEventsImpl (AWTEvent.PAINT_EVENT_MASK);
	      }
          }
      }
  }
""", """          }
      }
  }

  /**
   * A lightweight component in this container wants events: the next
   * heavyweight container gets them for it. (Lightweight ones in between do
   * not: they would take the events of the components around them.)
   */
  void enableForLightweight (long mask)
  {
    Container c = this;
    while (c != null && c.isLightweight ())
      c = c.parent;
    if (c == null || c.peer == null)
      return;
    if (c.dispatcher == null)
      c.dispatcher = new LightweightDispatcher (c);
    // Without the moves nobody would see the mouse enter and leave it
    if ((mask & AWTEvent.MOUSE_EVENT_MASK) != 0)
      mask |= AWTEvent.MOUSE_MOTION_EVENT_MASK;
    mask = (mask | AWTEvent.PAINT_EVENT_MASK)
      & (LightweightDispatcher.MOUSE | AWTEvent.KEY_EVENT_MASK
         | AWTEvent.FOCUS_EVENT_MASK | AWTEvent.PAINT_EVENT_MASK);
    if ((c.eventMask & mask) != mask)
      c.enableEventsImpl (mask);
  }
"""),
    ('return focusTraversalPolicy == null;', 'return focusTraversalPolicy != null;'),
])

patch('java/awt/Component.java', [
    ("""    if (isLightweight() && parent != null)
      parent.enableEventsImpl(eventsToEnable);
""", """    if (isLightweight() && parent != null)
      parent.enableForLightweight(eventsToEnable);
"""),
    ("""    peer.setEventMask(eventMask | oldEventMask());
    if (popups""", """    peer.setEventMask(eventMask | oldEventMask());
    if (isLightweight() && parent != null)
      parent.enableForLightweight(eventMask);
    if (popups"""),
    ("""    // XXX Implement.
    throw new Error("not implemented");
""", """    // AmigaOS has none
"""),
    # Lightweight components: the window's peer keeps the focus, as for all
    # others (IntuiWindowPeer.focus())
    ("                if (peer != null && !isLightweight())\n                  // This call",
     """                if (peer != null && isLightweight() && toplevel.peer != null)
                  toplevel.peer.requestFocus (this, false, false, 0);
                else if (peer != null && !isLightweight())
                  // This call""", 2),
    ("""                    if (peer != null
                        && !isLightweight()
""", """                    if (peer != null && isLightweight() && toplevel.peer != null)
                      toplevel.peer.requestFocus (this, false, false, 0);
                    else if (peer != null
                        && !isLightweight()
"""),
])
s = read('java/awt/Component.java')
a = s.index('  protected void firePropertyChange(String propertyName, Object oldValue,')
a = s.rindex('  /**', 0, a)
code = ''
for t, w in (('byte', 'Byte'), ('char', 'Character'), ('short', 'Short'),
             ('long', 'Long'), ('float', 'Float'), ('double', 'Double')):
    code += """  /** (JDK 1.5) */
  public void firePropertyChange(String propertyName, %s oldValue, %s newValue)
  {
    if (changeSupport != null && oldValue != newValue)
      changeSupport.firePropertyChange(propertyName, new %s(oldValue), new %s(newValue));
  }

""" % (t, t, w, w)
write('java/awt/Component.java', s[:a] + code + s[a:])

patch('java/awt/Window.java', [
    ("""    // FIXME
    //return null;
    throw new Error ("Not implemented");
""", """    return super.getAccessibleContext();
"""),
])
end_of('java/awt/Window.java', """
  protected class AccessibleAWTWindow extends AccessibleAWTContainer
  {
  }

  /** Tells if this is the active window (JDK 1.4) */
  public boolean isActive()
  {
    return KeyboardFocusManager.getCurrentKeyboardFocusManager().getActiveWindow() == this;
  }

  /** Tells if this window has the keyboard focus (JDK 1.4) */
  public boolean isFocused()
  {
    return KeyboardFocusManager.getCurrentKeyboardFocusManager().getFocusedWindow() == this;
  }

  /**
   * Centres the window over a component, or on the screen when that is null
   * or not showing (JDK 1.4)
   */
  public void setLocationRelativeTo(Component c)
  {
    Dimension screen = getToolkit().getScreenSize();
    int x = 0, y = 0, w = screen.width, h = screen.height;
    if (c != null && c.isShowing())
      {
        Point p = c.getLocationOnScreen();
        x = p.x;
        y = p.y;
        w = c.getWidth();
        h = c.getHeight();
      }
    x += (w - getWidth()) / 2;
    y += (h - getHeight()) / 2;
    setLocation(Math.max(0, Math.min(x, screen.width - getWidth())),
                Math.max(0, Math.min(y, screen.height - getHeight())));
  }
""")
for name in ('Frame', 'Dialog'):
    end_of('java/awt/%s.java' % name, """
protected class AccessibleAWT%s extends AccessibleAWTWindow
{
}
""" % name)

# Components without a font of their own made a new one with each getFont(),
# and each getRGB() of a system colour filled in all of them
patch('java/awt/Component.java', [
    ('      return new Font ("Dialog", Font.PLAIN, 12);', """      {
        if (defaultFont == null)
          defaultFont = new Font ("Dialog", Font.PLAIN, 12);
        return defaultFont;
      }"""),
    ('  public Font getFont()\n  {', """  public Font getFont()
  {
    // (the font of components that have none, see below)"""),
])
end_of('java/awt/Component.java', """
  /** The font of components that have none, see getFont() */
  private static Font defaultFont;
""")
# Colours multiplied with their alpha value: it was done the wrong way round,
# and with a colour model as the result that does not fit to the pixels
patch('java/awt/image/ColorModel.java', [
    ("""    if (this.isAlphaPremultiplied == isAlphaPremultiplied)
      return this;
""", """    if (this.isAlphaPremultiplied == isAlphaPremultiplied || ! hasAlpha())
      return this;
"""),
    ("    int alphaScale = (1<<getComponentSize(numColors)) - 1;\n",
     "    double alphaScale = (1 << getComponentSize(numColors)) - 1;\n"),
    ("	double alpha = pixels[i*numComponents+numColors]*alphaScale;\n",
     "	double alpha = pixels[i*numComponents+numColors]/alphaScale;\n"
     "	if (alpha == 0 && ! isAlphaPremultiplied)\n"
     "	  continue;\n"),
    ("""		pixels[offset] = pixels[offset]/alpha;
	    else
	      pixels[offset] = pixels[offset]*alpha;
""", """	      pixels[offset] = Math.floor(pixels[offset] * alpha + 0.5);
	    else
	      pixels[offset] = Math.floor(pixels[offset] / alpha + 0.5);
"""),
    ("    raster.setPixels(0, 0, w, h, pixels);", "    raster.setPixels(x, y, w, h, pixels);"),
])
patch('java/awt/image/DirectColorModel.java', [
    ("""    if (this.isAlphaPremultiplied == isAlphaPremultiplied)
      return this;
""", """    if (this.isAlphaPremultiplied == isAlphaPremultiplied || ! hasAlpha())
      return this;
"""),
    ("""    return new ComponentColorModel(cspace, bits, hasAlpha(),
				   isAlphaPremultiplied, // argument
				   transparency, transferType);
""", """    return new DirectColorModel(cspace, getPixelSize(), getRedMask(),
				getGreenMask(), getBlueMask(), getAlphaMask(),
				isAlphaPremultiplied, transferType);
"""),
])
patch('java/awt/image/ComponentColorModel.java', [
    ("""    if (this.isAlphaPremultiplied == isAlphaPremultiplied)
      return this;
""", """    if (this.isAlphaPremultiplied == isAlphaPremultiplied || ! hasAlpha())
      return this;
"""),
])
patch('java/awt/image/BufferedImage.java', [
    ("    colorModel = colorModel.coerceData(raster, premultiplied);\n",
     "    colorModel = colorModel.coerceData(raster, premultiplied);\n"
     "    isPremultiplied = colorModel.isAlphaPremultiplied();\n"),
])
patch('java/awt/image/ConvolveOp.java', [
    ("""    if (!src.isPremultiplied)
""", """    boolean multiply = src.getColorModel().hasAlpha() && !src.isPremultiplied;
    if (multiply)
"""),
    ("""    if (!src.getColorModel().equals(dst.getColorModel()))
""", """    if (multiply || !src.getColorModel().equals(dst.getColorModel()))
"""),
    ("""    filter(src1.getRaster(), dst1.getRaster());
""", """    filter(src1.getRaster(), dst1.getRaster());
    if (multiply)
      {
        dst1.colorModel = src1.colorModel;
        dst1.isPremultiplied = true;
        dst1.coerceData(false);
      }
"""),
    ("""      Graphics2D gg = dst.createGraphics();
      gg.setRenderingHints(hints);
      gg.drawImage(dst1, 0, 0, null);
      gg.dispose();
""", """      dst1.copyColors(dst);
"""),
])
end_of('java/awt/image/BufferedImage.java', """
  /**
   * Gives another image the colours of this one. With Graphics they would
   * be those of the screen.
   */
  void copyColors(BufferedImage dst)
  {
    int w = Math.min(getWidth(), dst.getWidth());
    int h = Math.min(getHeight(), dst.getHeight());
    int[] row = new int[w];
    for (int y = 0; y < h; y++)
      {
        getRGB(0, y, w, 1, row, 0, w);
        dst.setRGB(0, y, w, 1, row, 0, w);
      }
  }
""")
patch('java/awt/image/SampleModel.java', [
    ("	    getPixel(xx, yy, pixel, data);\n", "	    pixel = getPixel(xx, yy, pixel, data);\n", 3),
])
patch('java/awt/image/RescaleOp.java', [
    ("""    ColorModel scm = src.getColorModel();
    if (dst == null) dst = createCompatibleDestImage(src, null);

""", """    ColorModel scm = src.getColorModel();
    if (dst == null) dst = createCompatibleDestImage(src, null);

    // The usual case: the red, green and blue of each pixel
    if (scm.getColorSpace().isCS_sRGB() && scale.length <= 4 && scale.length != 2)
      {
        int n = scale.length;
        int[] s = new int[4];
        int[] o = new int[4];
        for (int i = 0; i < 4; i++)
          {
            // (alpha stays unless it has a factor of its own)
            boolean own = i < 3 || n == 4;
            s[i] = own ? (int) (scale[n == 1 ? 0 : i] * 4096 + 0.5f) : 4096;
            o[i] = own ? (int) (offsets[n == 1 ? 0 : i] * 4096) : 0;
          }
        int w = src.getWidth();
        int[] row = new int[w];
        for (int y = 0; y < src.getHeight(); y++)
          {
            src.getRGB(0, y, w, 1, row, 0, w);
            for (int x = 0; x < w; x++)
              {
                int c = row[x];
                row[x] = limit(((c >>> 24) * s[3] + o[3]) >> 12) << 24
                         | limit((((c >> 16) & 0xff) * s[0] + o[0]) >> 12) << 16
                         | limit((((c >> 8) & 0xff) * s[1] + o[1]) >> 12) << 8
                         | limit(((c & 0xff) * s[2] + o[2]) >> 12);
              }
            dst.setRGB(0, y, w, 1, row, 0, w);
          }
        return dst;
      }

"""),
])
end_of('java/awt/image/RescaleOp.java', """
  private static int limit(int c)
  {
    return c < 0 ? 0 : c > 255 ? 255 : c;
  }
""")
patch('java/awt/image/LookupOp.java', [
    ("""    // No alpha to ignore
    int[] dbuf = new int[src.getColorModel().getNumComponents()];
        
    // Filter the pixels
    for (int y = src.getMinY(); y < src.getHeight() + src.getMinY(); y++)
      for (int x = src.getMinX(); x < src.getWidth() + src.getMinX(); x++)
        dr.setPixel(x, y, lut.lookupPixel(sr.getPixel(x, y, dbuf), dbuf));
""", """    else
      {
        // No alpha to ignore
        int[] dbuf = new int[src.getColorModel().getNumComponents()];
        for (int y = src.getMinY(); y < src.getHeight() + src.getMinY(); y++)
          for (int x = src.getMinX(); x < src.getWidth() + src.getMinX(); x++)
            dr.setPixel(x, y, lut.lookupPixel(sr.getPixel(x, y, dbuf), dbuf));
      }
"""),
    ("""      Graphics2D gg = dst.createGraphics();
      gg.setRenderingHints(hints);
      gg.drawImage(tgt, 0, 0, null);
      gg.dispose();
""", """      tgt.copyColors(dst);
"""),
])
patch('java/awt/image/ColorConvertOp.java', [
    ("""    Graphics2D gg = dst.createGraphics();
    gg.setRenderingHints(hints);
    gg.drawImage(src, 0, 0, null);
    gg.dispose();
""", """    src.copyColors(dst);
"""),
    # There were too many bands for the new colour space
    ("""    // TODO: The plan is to create a scanline buffer for intermediate buffers.
""", """    // Shades of grey, what this is used for most
    if (spaces != null && spaces.length == 1
        && spaces[0].getType() == ColorSpace.TYPE_GRAY)
      {
        BufferedImage grey = dst;
        if (dst == null)
          grey = new BufferedImage(src.getWidth(), src.getHeight(),
                                   src.getColorModel().hasAlpha()
                                   ? BufferedImage.TYPE_INT_ARGB
                                   : BufferedImage.TYPE_BYTE_GRAY);
        int w = src.getWidth();
        int[] row = new int[w];
        for (int y = 0; y < src.getHeight(); y++)
          {
            src.getRGB(0, y, w, 1, row, 0, w);
            for (int x = 0; x < w; x++)
              {
                int c = row[x];
                int g = (77 * ((c >> 16) & 0xff) + 150 * ((c >> 8) & 0xff)
                         + 29 * (c & 0xff) + 128) >> 8;
                row[x] = c & 0xff000000 | g * 0x10101;
              }
            grey.setRGB(0, y, w, 1, row, 0, w);
          }
        return grey;
      }

    // TODO: The plan is to create a scanline buffer for intermediate buffers.
"""),
])
patch('java/awt/image/AffineTransformOp.java', [
    ("""      Graphics2D gr = (Graphics2D) dst.createGraphics ();
      gr.setRenderingHints (hints);	
      gr.drawImage (src, transform, null);
      return dst;
""", """      AffineTransform back;
      try
        {
          back = transform.createInverse ();
        }
      catch (NoninvertibleTransformException e)
        {
          throw new ImagingOpException (e.getMessage ());
        }
      boolean smooth = getInterpolationType () != TYPE_NEAREST_NEIGHBOR;
      int sw = src.getWidth (), sh = src.getHeight ();
      int w = dst.getWidth (), h = dst.getHeight ();
      int[] in = src.getRGB (0, 0, sw, sh, null, 0, sw);
      int[] row = new int[w];
      // Places in the source, in 1/65536 of a pixel
      int dx = (int) Math.floor (back.getScaleX () * 65536 + 0.5);
      int dy = (int) Math.floor (back.getShearY () * 65536 + 0.5);
      double[] p = new double[2];
      for (int y = 0; y < h; y++)
        {
          p[0] = 0.5;
          p[1] = y + 0.5;
          back.transform (p, 0, p, 0, 1);
          int sx = (int) Math.floor (p[0] * 65536);
          int sy = (int) Math.floor (p[1] * 65536);
          int from = -1, to = -1;
          for (int x = 0; x < w; x++, sx += dx, sy += dy)
            {
              int ix = sx >> 16, iy = sy >> 16;
              if (ix < 0 || iy < 0 || ix >= sw || iy >= sh)
                {
                  // The part in sight is in one piece
                  if (from >= 0)
                    break;
                  continue;
                }
              if (from < 0)
                from = x;
              to = x + 1;
              row[x] = smooth ? mix (in, sw, sh, sx - 32768, sy - 32768)
                              : in[iy * sw + ix];
            }
          if (from >= 0)
            dst.setRGB (from, y, to - from, 1, row, from, w);
        }
      return dst;
"""),
    ("""      // determine new size for the transformed raster.
      // Need to calculate transformed coordinates of the lower right
      // corner of the raster. The upper left corner is always (0,0)
              
      double x2 = (double) src.getWidth () + src.getMinX ();
      double y2 = (double) src.getHeight () + src.getMinY ();
      Point2D p2 = getPoint2D (new Point2D.Double (x2,y2), null);

      Rectangle2D rect = new Rectangle (0, 0, (int) p2.getX (), (int) p2.getY ());
      return rect.getBounds ();
""", """      return transform.createTransformedShape (src.getBounds ()).getBounds2D ();
"""),
    ("""      Rectangle rect = (Rectangle) getBounds2D (src);
""", """      Rectangle2D bounds = getBounds2D (src);
      Rectangle rect = new Rectangle ((int) Math.ceil (bounds.getMaxX () - 1e-6),
                                      (int) Math.ceil (bounds.getMaxY () - 1e-6));
"""),
    ("      if (rect.getWidth () == 0 || rect.getHeight () == 0) ",
     "      if (rect.getWidth () <= 0 || rect.getHeight () <= 0) "),
])
end_of('java/awt/image/AffineTransformOp.java', """
    /**
     * The mean colour of the four pixels around a place, which is given in
     * 1/65536 of a pixel
     */
    private static int mix (int[] in, int w, int h, int sx, int sy)
    {
      int x = sx >> 16, y = sy >> 16;
      int fx = (sx >> 8) & 0xff, fy = (sy >> 8) & 0xff;
      int x1 = Math.min (x + 1, w - 1), y1 = Math.min (y + 1, h - 1) * w;
      if (x < 0)
        x = 0;
      y = y < 0 ? 0 : y * w;
      int a = in[y + x], b = in[y + x1], c = in[y1 + x], d = in[y1 + x1];
      int fa = (256 - fx) * (256 - fy), fb = fx * (256 - fy);
      int fc = (256 - fx) * fy, fd = fx * fy;
      int result = 0;
      if ((a & b & c & d) >>> 24 != 0xff)
        {
          // Transparent pixels must not add their colour
          int aa = a >>> 24, ab = b >>> 24, ac = c >>> 24, ad = d >>> 24;
          int alpha = (aa * fa + ab * fb + ac * fc + ad * fd + 32768) >>> 16;
          if (alpha == 0)
            return 0;
          result = alpha << 24;
          fa = (fa >> 4) * aa;
          fb = (fb >> 4) * ab;
          fc = (fc >> 4) * ac;
          fd = (fd >> 4) * ad;
          int sum = fa + fb + fc + fd;
          for (int s = 0; s <= 16; s += 8)
            {
              long v = (long) ((a >> s) & 0xff) * fa + (long) ((b >> s) & 0xff) * fb
                       + (long) ((c >> s) & 0xff) * fc + (long) ((d >> s) & 0xff) * fd;
              result |= (int) ((v + (sum >> 1)) / Math.max (1, sum)) << s;
            }
          return result;
        }
      for (int s = 0; s <= 16; s += 8)
        result |= ((((a >> s) & 0xff) * fa + ((b >> s) & 0xff) * fb
                    + ((c >> s) & 0xff) * fc + ((d >> s) & 0xff) * fd + 32768) >>> 16) << s;
      return result | 0xff000000;
    }
""")

# An ellipse was an Arc2D of 360 degrees, with sines and cosines that are a
# little off: Area could not deal with where its ends meet
s = read('java/awt/geom/Ellipse2D.java')
i = s.index('    return new Arc2D.ArcIterator(this, at);')
s = s[:i] + '    return new EllipseIterator(this, at);' + s[i + len('    return new Arc2D.ArcIterator(this, at);'):]
write('java/awt/geom/Ellipse2D.java', s)
end_of('java/awt/geom/Ellipse2D.java', """
  /** Four curves, one after the other */
  private static final class EllipseIterator implements PathIterator
  {
    /** Distance of the control points from the middle of a side */
    private static final double A = 0.5 + 0.5522847498307933 * 0.5;
    private static final double B = 1.0 - A;
    private static final double[][] CURVES = {
      { 1.0, A, A, 1.0, 0.5, 1.0 }, { B, 1.0, 0.0, A, 0.0, 0.5 },
      { 0.0, B, B, 0.0, 0.5, 0.0 }, { A, 0.0, 1.0, B, 1.0, 0.5 }
    };

    private final double x, y, w, h;
    private final AffineTransform transform;
    /** 0: the first point, 1 to 4: the curves, 5: the end of the path */
    private int index;

    EllipseIterator(Ellipse2D e, AffineTransform transform)
    {
      x = e.getX();
      y = e.getY();
      w = e.getWidth();
      h = e.getHeight();
      this.transform = transform;
      if (w < 0 || h < 0)
        index = 6;
    }

    public int getWindingRule()
    {
      return WIND_NON_ZERO;
    }

    public boolean isDone()
    {
      return index > 5;
    }

    public void next()
    {
      index++;
    }

    public int currentSegment(double[] coords)
    {
      if (index == 5)
        return SEG_CLOSE;
      if (index == 0)
        {
          coords[0] = x + w;
          coords[1] = y + h * 0.5;
          if (transform != null)
            transform.transform(coords, 0, coords, 0, 1);
          return SEG_MOVETO;
        }
      double[] c = CURVES[index - 1];
      for (int i = 0; i < 6; i += 2)
        {
          coords[i] = x + c[i] * w;
          coords[i + 1] = y + c[i + 1] * h;
        }
      if (transform != null)
        transform.transform(coords, 0, coords, 0, 3);
      return SEG_CUBICTO;
    }

    public int currentSegment(float[] coords)
    {
      double[] c = new double[6];
      int type = currentSegment(c);
      for (int i = 0; i < 6; i++)
        coords[i] = (float) c[i];
      return type;
    }
  }
""")

# Listeners for the events of all components (Swing closes its menus with one)
patch('java/awt/Toolkit.java', [
    ("""    // FIXME
  }

  public void removeAWTEventListener(AWTEventListener listener)
  {
    // FIXME
  }
""", """    if (listener == null)
      return;
    synchronized (Toolkit.class)
      {
        removeAWTEventListener(listener);
        int n = listeners == null ? 0 : listeners.length;
        AWTEventListenerProxy[] l = new AWTEventListenerProxy[n + 1];
        if (n > 0)
          System.arraycopy(listeners, 0, l, 0, n);
        l[n] = new AWTEventListenerProxy(eventMask, listener);
        listeners = l;
      }
  }

  public void removeAWTEventListener(AWTEventListener listener)
  {
    synchronized (Toolkit.class)
      {
        int n = listeners == null ? 0 : listeners.length;
        for (int i = 0; i < n; i++)
          if (listeners[i].getListener() == listener)
            {
              AWTEventListenerProxy[] l = null;
              if (n > 1)
                {
                  l = new AWTEventListenerProxy[n - 1];
                  System.arraycopy(listeners, 0, l, 0, i);
                  System.arraycopy(listeners, i + 1, l, i, n - 1 - i);
                }
              listeners = l;
              return;
            }
      }
  }

  /** The listeners for all components; null when there are none */
  static volatile AWTEventListenerProxy[] listeners;

  /** Tells them about an event that a component gets */
  static void tellListeners(AWTEvent e)
  {
    AWTEventListenerProxy[] l = listeners;
    if (l != null)
      for (int i = 0; i < l.length; i++)
        l[i].eventDispatched(e);
  }
"""),
    ("""  public AWTEventListener[] getAWTEventListeners()
  {
    return null;
""", """  public AWTEventListener[] getAWTEventListeners()
  {
    return getAWTEventListeners(-1L);
"""),
    ("""  public AWTEventListener[] getAWTEventListeners(long mask)
  {
    return null;
""", """  public AWTEventListener[] getAWTEventListeners(long mask)
  {
    AWTEventListenerProxy[] l = listeners;
    int n = 0;
    if (l != null)
      for (int i = 0; i < l.length; i++)
        if ((l[i].getEventMask() & mask) != 0)
          n++;
    AWTEventListener[] result = new AWTEventListener[n];
    for (int i = 0, k = 0; k < n; i++)
      if ((l[i].getEventMask() & mask) != 0)
        result[k++] = l[i];
    return result;
"""),
    ("import java.awt.event.AWTEventListener;\n",
     "import java.awt.event.AWTEventListener;\nimport java.awt.event.AWTEventListenerProxy;\n"),
])
patch('java/awt/Component.java', [
    ("""  void dispatchEventImpl (AWTEvent e)
  {
""", """  void dispatchEventImpl (AWTEvent e)
  {
    if (Toolkit.listeners != null)
      Toolkit.tellListeners(e);
"""),
])
# What is disabled has the colour for that, not shades of grey
patch('javax/swing/plaf/basic/BasicMenuItemUI.java', [
    ("          g.setColor(Color.gray);\n",
     "          g.setColor(UIManager.getColor(getPropertyPrefix() + \".disabledForeground\"));\n"),
    ("            g.setColor(disabledForeground);\n",
     "            g.setColor(UIManager.getColor(getPropertyPrefix() + \".disabledForeground\"));\n"),
])
patch('javax/swing/plaf/basic/BasicTextUI.java', [
    ("""        color = UIManager.getColor(prefix + ".inactiveBackground");
        textComponent.setDisabledTextColor(color);
""", """        color = UIManager.getColor(prefix + ".inactiveForeground");
        textComponent.setDisabledTextColor(color);
"""),
])
patch('javax/swing/plaf/basic/BasicArrowButton.java', [
    ("       g.setColor(Color.GRAY);\n", "       g.setColor(Color.WHITE);\n", 4),
])
s = read('javax/swing/plaf/basic/BasicLabelUI.java')
i = s.index("    g.setColor(l.getBackground().brighter());")
j = s.index("    g.setColor(l.getBackground().darker());", i)
k = s.index("    g.setColor(saved_color);", j)
s = (s[:i] + '    g.setColor(javax.swing.UIManager.getColor("Label.disabledForeground"));'
     + s[i + len("    g.setColor(l.getBackground().brighter());"):j] + s[k:])
write('javax/swing/plaf/basic/BasicLabelUI.java', s)
# The one of Swing expected only Swing components
patch('javax/swing/plaf/basic/BasicLookAndFeel.java', [
    ("""          && (((JComponent)target).getClientProperty(DONT_CANCEL_POPUP) == null
""", """          && (! (target instanceof JComponent)
          || ((JComponent)target).getClientProperty(DONT_CANCEL_POPUP) == null
"""),
])
patch('java/awt/SystemColor.java', [
    ('    Toolkit.getDefaultToolkit().loadSystemColors(colors);\n    return', """    if (! loaded)
      {
        Toolkit.getDefaultToolkit().loadSystemColors(colors);
        loaded = true;
      }
    return"""),
])
end_of('java/awt/SystemColor.java', """
  /** Whether the toolkit has filled in the colors */
  private static boolean loaded;
""")

# Whole numbers instead of six objects and calls with doubles
patch('java/awt/Rectangle.java', [
    ("""    Rectangle res = new Rectangle();
    intersect(this, r, res);
    return res;
""", """    int x1 = x > r.x ? x : r.x;
    int y1 = y > r.y ? y : r.y;
    int x2 = x + width < r.x + r.width ? x + width : r.x + r.width;
    int y2 = y + height < r.y + r.height ? y + height : r.y + r.height;
    return new Rectangle(x1, y1, x2 - x1, y2 - y1);
"""),
    ("""    Rectangle res = new Rectangle();
    union(this, r, res);
    return res;
""", """    int x1 = x < r.x ? x : r.x;
    int y1 = y < r.y ? y : r.y;
    int x2 = x + width > r.x + r.width ? x + width : r.x + r.width;
    int y2 = y + height > r.y + r.height ? y + height : r.y + r.height;
    return new Rectangle(x1, y1, x2 - x1, y2 - y1);
"""),
])

# ----- Swing itself -----

# A repaint() while the RepaintManager was painting got lost
patch('javax/swing/RepaintManager.java', [
    ("""      try
        {
          ThreadGroup threadGroup""", """      setLive(false);
      try
        {
          ThreadGroup threadGroup"""),
    ("""      finally
        {
          setLive(false);
        }
""", """      finally
        {
        }
"""),
])

# invalidate() stops at a parent that is invalid already. Called while the
# parent is laid out it got lost: the parent became valid, its child stayed
# invalid, and no later revalidate() got past the child (a page without scroll
# bars after its picture had come).
patch('javax/swing/RepaintManager.java', [
    ("""    if (invalidComponents.contains(validateRoot))
      return;
""", """    for (c = component; c != validateRoot; c = c.getParent())
      if (c.getParent().isValid())
        c.getParent().invalidate();

    if (invalidComponents.contains(validateRoot))
      return;
"""),
    ("""        comp.validate();
""", """        if (! comp.isValid())
          again = 0;
        else if (again < 3 && hasInvalidChild((java.awt.Container) comp))
          {
            // The limit is for a layout that always calls revalidate()
            again++;
            comp.invalidate();
          }
        comp.validate();
"""),
])
end_of('javax/swing/RepaintManager.java', """
  /** How often a component was laid out again for the sake of its children */
  private int again;

  private static boolean hasInvalidChild(java.awt.Container c)
  {
    for (int i = c.getComponentCount() - 1; i >= 0; i--)
      {
        Component child = c.getComponent(i);
        if (child.isVisible() && (! child.isValid()
            || child instanceof java.awt.Container
               && hasInvalidChild((java.awt.Container) child)))
          return true;
      }
    return false;
  }
""")

# BasicLookAndFeel puts more than 400 values into its table before the first
# window can open, among them 550 key strokes that are parsed from texts. On
# a 68000 that takes ages, and a program uses a tenth of it. The table is
# cut into sections here ("Button.", "Label.", ...): BasicDefaults makes a
# section when somebody asks for the first value in it, and BasicKeys the
# key strokes of a component when it gets its first.
F = 'javax/swing/plaf/basic/BasicLookAndFeel.java'
s = read(F)


def elements(s, i):
    """Splits an array initializer; returns the values and where it ends"""
    out, depth, start = [], 0, i
    while True:
        c = s[i]
        if c in '"\'':
            i += 1
            while s[i] != c:
                i += 2 if s[i] == '\\' else 1
        elif s.startswith('//', i):
            i = s.index('\n', i)
            continue
        elif s.startswith('/*', i):
            i = s.index('*/', i) + 2
            continue
        elif c in '({[':
            depth += 1
        elif c in ')}]':
            if depth == 0:
                if s[start:i].strip():
                    out.append(s[start:i].strip())
                return out, i
            depth -= 1
        elif c == ',' and depth == 0:
            out.append(s[start:i].strip())
            start = i + 1
        i += 1


START = 'uiDefaults = new Object[] {'
method = s.index('  protected void initComponentDefaults(UIDefaults defaults)')
a = s.index('  {', method)
i = s.index(START, method) + len(START)
values, end = elements(s, i)
assert len(values) == 874
end = s.index('\n  }\n', end) + 5
s = s[:a] + """  {
    if (defaults instanceof BasicDefaults)
      return;           // makes them when they are needed
    BasicDefaults.all(defaults);
  }
""" + s[end:]
assert s.count('UIDefaults def = new UIDefaults();') == 1
s = s.replace('UIDefaults def = new UIDefaults();', 'UIDefaults def = new BasicDefaults();')
write(F, s)

sections, keys, shared = {}, [], {}
# (local variables in BasicLookAndFeel)
COLOURS = {'highLight': '249, 247, 246', 'light': '239, 235, 231',
           'shadow': '139, 136, 134', 'darkShadow': '16, 16, 16'}


def share(m):
    """Values that occur often are made once"""
    v = re.sub(r'\s+', ' ', m.group(0))
    for name, rgb in COLOURS.items():
        v = v.replace('(%s)' % name, '(%s)' % rgb)
    if v not in shared:
        shared[v] = 'v%d' % len(shared)
    return ('(Color) ' if 'new Color' in v[:9] else '') + 'v(%s)' % shared[v][1:]


for k, v in zip(values[::2], values[1::2]):
    prefix = k.strip('"').split('.')[0]
    if 'LazyInputMap(' in v:
        m = re.fullmatch(r'new UIDefaults\.LazyInputMap\(new Object\[\]\s*\{(.*)\}\s*\)', v, re.S)
        assert m, v
        strokes = elements(m.group(1) + '}', 0)[0]
        strokes = [re.sub(r'KeyStroke\.getKeyStroke\(\s*("[^"]*")\s*\)', r'\1', x) for x in strokes]
        assert all(x[0] == '"' for x in strokes) and len(strokes) % 2 == 0, strokes
        keys.append(strokes)
        v = 'new BasicKeys(%d)' % (len(keys) - 1)
    else:
        v = re.sub(r'new ColorUIResource\((?:new (?:Color|ColorUIResource)\([^()]*\)|[^()]*)\)', share, v)
        v = re.sub(r'new FontUIResource\([^()]*\)', share, v)
        v = re.sub(r'new Integer\([^()]*\)', share, v)
        if 'defaultButtonWindowKeyBindings' in k:
            for stroke in ('"ENTER"', '"released ENTER"', '"ctrl ENTER"', '"ctrl released ENTER"'):
                assert stroke in v
                v = v.replace(stroke, 'KeyStroke.getKeyStroke(10, %d, %s)' % (
                    2 if 'ctrl' in stroke else 0, 'true' if 'released' in stroke else 'false'))
    if re.search(r'([bB]order|[iI]con)"$', k):
        v = '(own = own(%s)) != null ? own : (Object) %s' % (k, v)
    sections.setdefault(prefix, []).append((k, v))

# only the look and feel has something for these
sections.setdefault('FileView', [])

HEAD = """package javax.swing.plaf.basic;

import java.awt.*;
import java.util.*;
import javax.swing.*;
import javax.swing.border.*;
import javax.swing.plaf.*;

/* Made by ci/swing.py from the table in BasicLookAndFeel */

"""
makers = ''
code = HEAD + """public class BasicDefaults extends UIDefaults
{
"""
for v, n in shared.items():
    makers += '      case %s: v = %s; break;\n' % (n[1:], v)
code += """
  /* The values that occur more than once, made when they are needed */
  private static final Object[] shared = new Object[%d];

  private static Object v(int n)
  {
    Object v = shared[n];
    if (v != null)
      return v;
    switch (n)
      {
%%s      }
    shared[n] = v;
    return v;
  }
""" % len(shared) % makers
code += """
  /** The sections that are not made yet */
  private final HashMap open = new HashMap();

  public BasicDefaults()
  {
    for (int i = 0; i < NAMES.length; i++)
      open.put(NAMES[i], new Integer(i));
  }

  /** Adds the values of a section; the look and feel may change them */
  protected void addSection(String name, Object[] values)
  {
    for (int i = 0; i < values.length; i += 2)
      if (values[i + 1] != null && ! super.containsKey(values[i]))
        super.put(values[i], values[i + 1]);
  }

  /**
   * The border or icon that a look and feel has instead of the basic one,
   * or null (the basic one is not made then: each has a class of its own)
   */
  protected Object own(String key)
  {
    return null;
  }

  private String last;

  private void load(Object key)
  {
    if (open.isEmpty() || ! (key instanceof String))
      return;
    String k = (String) key;
    // mostly the same component as the last time
    if (last != null && k.startsWith(last) && k.length() > last.length()
        && k.charAt(last.length()) == '.')
      return;
    int dot = k.indexOf('.');
    if (dot > 0)
      k = k.substring(0, dot);
    Integer n = (Integer) open.remove(k);
    if (n != null)
      addSection(k, section(n.intValue()));
    if (dot > 0)
      last = k;
  }

  private void loadAll()
  {
    for (int i = 0; i < NAMES.length; i++)
      if (open.containsKey(NAMES[i]))
        load(NAMES[i]);
  }

  static void all(UIDefaults defaults)
  {
    BasicDefaults basic = new BasicDefaults();
    for (int i = 0; i < NAMES.length; i++)
      defaults.putDefaults(basic.section(i));
  }

  public Object get(Object key, Locale loc)
  {
    load(key);
    return super.get(key, loc);
  }

  public synchronized boolean containsKey(Object key)
  {
    load(key);
    return super.containsKey(key);
  }

  public Enumeration keys()
  {
    loadAll();
    return super.keys();
  }

  public Set keySet()
  {
    loadAll();
    return super.keySet();
  }

  public Set entrySet()
  {
    loadAll();
    return super.entrySet();
  }

  private static final String[] NAMES = { %s };

  private Object[] section(int n)
  {
    switch (n)
      {
%s      default: return new Object[0];
      }
  }
""" % (', '.join('"%s"' % p for p in sections),
       ''.join('      case %d: return s%d();\n' % (i, i) for i in range(len(sections))))
for i, (p, kv) in enumerate(sections.items()):
    code += '\n  /* %s */\n  private Object[] s%d()\n  {\n    Object own;\n    return new Object[] {\n' % (p, i)
    code += ',\n'.join('      %s, %s' % x for x in kv) + '\n    };\n  }\n'
write('javax/swing/plaf/basic/BasicDefaults.java', code + '}\n')

VK = dict((n, int(v, 0) if v[0] != "'" else ord(v[1]) if len(v) == 3 else ord(eval(v))) for n, v in
          re.findall(r"int\s+VK_(\w+)\s*=\s*('(?:\\.|[^'])'|\w+)\s*;", read('java/awt/event/KeyEvent.java')))
MASKS = {'shift': 0x41, 'ctrl': 0x82, 'control': 0x82, 'meta': 0x104, 'alt': 0x208}


def keystroke(text):
    """The text of a key stroke as a text of two characters: key and modifiers"""
    words, mods = text.strip('"').split(), 0
    for w in words[:-1]:
        if w == 'released':
            mods |= 0x8000
        elif w != 'pressed':
            mods |= MASKS[w]
    return '"\\u%04x\\u%04x"' % (VK[words[-1]], mods) if VK[words[-1]] not in (10, 13, 34, 92) else \
        '"\\%s\\u%04x"' % ({10: 'n', 13: 'r', 34: '"', 92: '\\'}[VK[words[-1]]], mods)


code = HEAD + """public class BasicKeys implements UIDefaults.LazyValue
{
  private final int number;

  public BasicKeys(int number)
  {
    this.number = number;
  }

  public Object createValue(UIDefaults table)
  {
    InputMapUIResource map = new InputMapUIResource();
    String[] s = strokes(number);
    for (int i = 0; i < s.length; i += 2)
      {
        int mods = s[i].charAt(1);
        map.put(KeyStroke.getKeyStroke(s[i].charAt(0), mods & 0x7fff, mods >= 0x8000), s[i + 1]);
      }
    return map;
  }

  /* Each key stroke is a key code and its modifiers (0x8000: released) */
  private static String[] strokes(int n)
  {
    switch (n)
      {
%s      }
    return new String[0];
  }
""" % ''.join('      case %d: return k%d();\n' % (i, i) for i in range(len(keys)))
for i, k in enumerate(keys):
    code += '\n  private static String[] k%d()\n  {\n    return new String[] {\n' % i
    code += ',\n'.join('      %s, %s' % (keystroke(k[j]), k[j + 1]) for j in range(0, len(k), 2)) + '\n    };\n  }\n'
write('javax/swing/plaf/basic/BasicKeys.java', code + '}\n')

# KeyStroke objects without reflection, and the names of the keys without
# looking at all fields of KeyEvent
s = read('java/awt/AWTKeyStroke.java')
a = s.rindex('  /**', 0, s.index('  private static HashMap vktable;'))
b = s.index('    return vktable;\n  }\n', a) if s.count('    return vktable;\n  }\n') == 1 else -1
write('java/awt/AWTKeyStroke.java', s[:a] + '  // the names of the keys: see KeyNames\n' + s[b + len('    return vktable;\n  }\n'):])
patch('java/awt/AWTKeyStroke.java', [
    ('  // the names of the keys: see KeyNames\n', """  /** Makes the objects if there is a subclass (KeyStroke of Swing) */
  private static AWTKeyStroke factory;

  /** For KeyStroke only: like registerSubclass(), but without reflection */
  protected static void registerFactory(AWTKeyStroke f)
  {
    factory = f;
    ctor = null;
    cache.clear();
    recent = null;
  }

  protected AWTKeyStroke create(char keyChar, int keyCode, int modifiers,
                                boolean onKeyRelease)
  {
    return new AWTKeyStroke(keyChar, keyCode, modifiers, onKeyRelease);
  }

"""),
    ("""    if (c == null)
      stroke = new AWTKeyStroke(keyChar, keyCode, modifiers, release);
""", """    if (c == null)
      stroke = factory != null ? factory.create(keyChar, keyCode, modifiers, release)
        : new AWTKeyStroke(keyChar, keyCode, modifiers, release);
"""),
    ("""    Integer code = (Integer) getVKTable().get(token);
    if (code == null || t.hasMoreTokens())
      throw new IllegalArgumentException();
    return getAWTKeyStroke(KeyEvent.CHAR_UNDEFINED, code.intValue(),
                           modifiers, released);
""", """    int code = KeyNames.code(token);
    if (code < 0 || t.hasMoreTokens())
      throw new IllegalArgumentException();
    return getAWTKeyStroke(KeyEvent.CHAR_UNDEFINED, code,
                           extend(modifiers), released);
"""),
])
# (searched from the start: what menus and text fields ask for comes first)
COMMON = ['ESCAPE', 'ENTER', 'UP', 'DOWN', 'LEFT', 'RIGHT', 'KP_UP', 'KP_DOWN', 'KP_LEFT', 'KP_RIGHT', 'SPACE', 'TAB']
write('java/awt/KeyNames.java', """package java.awt;

/* Made by ci/swing.py from the constants in KeyEvent */

final class KeyNames
{
  private static final String NAMES = "%s ";

  /** The code of a key ("ENTER", "F1", "A"), -1: there is none */
  static int code(String name)
  {
    char c = name.length() == 1 ? name.charAt(0) : ' ';
    if (c >= 'A' && c <= 'Z' || c >= '0' && c <= '9')
      return c;
    int i = NAMES.indexOf(" " + name + "=");
    if (i < 0)
      return -1;
    i += name.length() + 2;
    return Integer.parseInt(NAMES.substring(i, NAMES.indexOf(' ', i)));
  }
}
""" % ''.join(' %s=%d' % (k, VK[k]) for k in COMMON + [k for k in VK if len(k) > 1 and k not in COMMON]))
patch('javax/swing/KeyStroke.java', [
    ('    AWTKeyStroke.registerSubclass(KeyStroke.class);\n', """    AWTKeyStroke.registerFactory(new KeyStroke());
  }

  protected AWTKeyStroke create(char keyChar, int keyCode, int modifiers,
                                boolean onKeyRelease)
  {
    return new KeyStroke(keyChar, keyCode, modifiers, onKeyRelease);
""")])

# The user interface objects of the basic look and feel without reflection
names = re.findall(r'"\w+UI", "javax\.swing\.plaf\.basic\.Basic(\w+)"', read(F))
names = [n for n in names if os.path.exists(os.path.join(CP, 'javax/swing/plaf/basic/Basic%s.java' % n))]
write('javax/swing/plaf/basic/BasicUIs.java', """package javax.swing.plaf.basic;

import java.util.HashMap;
import javax.swing.JComponent;
import javax.swing.plaf.ComponentUI;

/* Made by ci/swing.py from the table in BasicLookAndFeel */

public final class BasicUIs
{
  private static final String[] NAMES = { %s };
  private static HashMap numbers;

  /** What createUI() of a class of this package returns, null: not known */
  public static synchronized ComponentUI create(String className, JComponent c)
  {
    if (! className.startsWith("javax.swing.plaf.basic.Basic"))
      return null;
    if (numbers == null)
      {
        numbers = new HashMap();
        for (int i = 0; i < NAMES.length; i++)
          numbers.put(NAMES[i], new Integer(i));
      }
    Integer n = (Integer) numbers.get(className.substring(28));
    if (n == null)
      return null;
    switch (n.intValue())
      {
%s      default: return null;
      }
  }
}
""" % (', '.join('"%s"' % n for n in names),
       ''.join('      case %d: return Basic%s.createUI(c);\n' % x for x in enumerate(names))))
patch('javax/swing/UIDefaults.java', [
    ("""    String classId = target.getUIClassID ();
""", """    String classId = target.getUIClassID ();
    Object uiName = get(classId);
    if (uiName instanceof String)
      {
        ComponentUI ui = javax.swing.plaf.basic.BasicUIs.create((String) uiName, target);
        if (ui != null)
          return ui;
      }
"""),
    ("""        if (loader == null)
          loader = ClassLoader.getSystemClassLoader();
""", """        if (loader == null)
          return Class.forName(className);
"""),
])

# One class for each of the many small actions of a component costs 20 ms to
# load on a 14 MHz 68020 and 5 KB: one class with a switch does the same.
for f in ('Slider', 'ScrollPane', 'SplitPane', 'ScrollBar'):
    name = 'javax/swing/plaf/basic/Basic%sUI.java' % f
    s = read(name)
    cases = []
    while True:
        m = re.search(r'new AbstractAction\(("\w+")\)\s*\{\s*public void actionPerformed\(ActionEvent event\)\s*\{', s)
        if not m:
            break
        depth, i = 1, m.end()
        while depth:
            depth += {'{': 1, '}': -1}.get(s[i], 0)
            i += 1
        body = s[m.end():i - 1]
        i = s.index('}', i) + 1
        s = s[:m.start()] + 'new KeyAction(%s, %d)' % (m.group(1), len(cases)) + s[i:]
        cases.append(body)
    assert len(cases) > 5
    write(name, s)
    end_of(name, """
  /** What the keys do (all of them in one class) */
  private class KeyAction extends AbstractAction
  {
    private final int number;

    KeyAction(String name, int number)
    {
      super(name);
      this.number = number;
    }

    public void actionPerformed(ActionEvent event)
    {
      switch (number)
        {
%s        }
    }
  }
""" % ''.join('        case %d:\n          {%s}\n          break;\n' % x for x in enumerate(cases)))

# The same for the 38 actions of a text field: the real one is made when it
# is needed
F = 'javax/swing/text/DefaultEditorKit.java'
s = read(F)
a = s.index('  private static Action[] defaultActions')
b = s.index('};', a)
kit = re.findall(r'new (\w+)\(\)', s[a:b])
texts = dict(re.findall(r'class (\w+Action)\b[^{]*\{.*?super\((\w+)', s, re.S))
s = s[:a] + '  private static Action[] defaultActions = new Action[] {\n' + \
    ',\n'.join('    new KitAction(%s, %d)' % (texts[k], i) for i, k in enumerate(kit)) + '\n  ' + s[b:]
write(F, s)
end_of(F, """
  /** Stands for one of the actions until somebody uses it */
  private static class KitAction extends TextAction
  {
    private final int number;
    private Action action;

    KitAction(String name, int number)
    {
      super(name);
      this.number = number;
    }

    public void actionPerformed(ActionEvent event)
    {
      if (action == null)
        action = create(number);
      action.actionPerformed(event);
    }

    private static Action create(int n)
    {
      switch (n)
        {
%s        default: return null;
        }
    }
  }
""" % ''.join('        case %d: return new %s();\n' % x for x in enumerate(kit)))

# No regular expressions for a new line
patch('javax/swing/text/PlainDocument.java', [('str.replaceAll("\\n", " ")', "str.replace('\\n', ' ')")])

# The look and feel that programs get: de.jamiga.swing.AmigaLookAndFeel.
# (Metal is made for more colours and a faster computer.)
s = read('javax/swing/UIManager.java')
s = s.replace('new LookAndFeelInfo("Metal",', 'new LookAndFeelInfo("Amiga", "de.jamiga.swing.AmigaLookAndFeel"),\n    new LookAndFeelInfo("Metal",')
s = s.replace('setLookAndFeel(new MetalLookAndFeel())', 'setLookAndFeel(new de.jamiga.swing.AmigaLookAndFeel())')
s = re.sub(r'import javax\.swing\.plaf\.metal\.\w+;\n', '', s)
assert 'new MetalLookAndFeel' not in s
write('javax/swing/UIManager.java', s)
s = read('javax/swing/LookAndFeel.java')
write('javax/swing/LookAndFeel.java', s.replace('import javax.swing.plaf.metal.MetalLookAndFeel;\n', ''))

# Texts are drawn with drawString(): there is no TextLayout here
F = 'javax/swing/plaf/basic/BasicGraphicsUtils.java'
s = read(F)
MARK = '  static void drawStringUnderlineCharAt(JComponent c, Graphics g, String text,'
a = s.index(MARK)
b = s.index('  /**\n   * Draws a rectangle, simulating a dotted stroke', a)
s = s[:a] + MARK + """
                                        int underlinedIndex,
                                        int x, int y)
  {
    drawStringUnderlineCharAt(g, text, underlinedIndex, x, y);
  }

""" + s[b:]
a = s.index('  public static void drawStringUnderlineCharAt(')
b = s.index('  /**\n   * Draws a string on the specified component.', a)
s = s[:a] + """  public static void drawStringUnderlineCharAt(Graphics g, String text,
                                               int underlinedIndex,
                                               int x, int y)
  {
    int length = text.length();
    if (length == 0)
      return;
    g.drawString(text, x, y);
    if (underlinedIndex >= 0 && underlinedIndex < length)
      {
        FontMetrics fm = g.getFontMetrics();
        g.fillRect(x + fm.stringWidth(text.substring(0, underlinedIndex)), y + 1,
                   fm.charWidth(text.charAt(underlinedIndex)), 1);
      }
  }

""" + s[b:]
write(F, s)
F = 'javax/swing/plaf/basic/BasicButtonListener.java'
s = read(F)
a = s.index('    // Store the TextLayout for this in a client property')
write(F, s[:a] + s[s.index('  }\n  \n  protected void checkOpacity', a):])
F = 'javax/swing/plaf/basic/BasicMenuItemUI.java'
s = read(F)
a = s.index('      // TextLayout caching for speed-up drawing of text.')
write(F, s[:a] + s[s.index('    }\n  }\n', a):])
patch('javax/swing/plaf/basic/BasicButtonUI.java', [
    ('        // FIXME: Underline mnemonic.\n', '', 2),
    ('BasicGraphicsUtils.drawString(b, g, text, -1, textRect.x,',
     'BasicGraphicsUtils.drawStringUnderlineCharAt(g, text, b.getDisplayedMnemonicIndex(), textRect.x,', 2),
])

# Painting: no picture of the size of the window that is painted first and
# copied then. The commands go into a list that is drawn at once.
F = 'javax/swing/JComponent.java'
s = read(F)
a = s.index('    RepaintManager rm = RepaintManager.currentManager(this);\n', s.index('  public void paint(Graphics g)'))
b = s.index('        if (getClientProperty("bufferedDragging") != null', a)
s = s[:a] + """    boolean collect = de.jamiga.intuition.peer.IntuiWindowGfx.beginPaint(g);
    try
      {
""" + s[b:]
b = s.index('            paintChildren(g2);\n          }\n      }\n  }\n', a)
s = s[:b] + """            paintChildren(g2);
          }
      }
    finally
      {
        if (collect)
          de.jamiga.intuition.peer.IntuiWindowGfx.endPaint(g);
      }
  }
""" + s[b + len('            paintChildren(g2);\n          }\n      }\n  }\n'):]
a = s.index('    RepaintManager rm = RepaintManager.currentManager(this);\n', s.index('  void paintImmediately2(Rectangle r)'))
b = s.index('    isRepainting = false;', a)
s = s[:a] + '    paintSimple(r);\n' + s[b:]
a = s.index('  private void paintDoubleBuffered(Rectangle r)')
a = s.rindex('  /**', 0, a)
s = s[:a] + s[s.index('  /**', s.index('  }\n', a)):]
write(F, s)

# On paper: every text is as wide as on the screen, see PaperGraphics
patch(F, [
    ("  public void paint(Graphics g)\n  {\n", """  public void paint(Graphics g)
  {
    g = de.jamiga.intuition.peer.IntuiToolkit.paper(g);
"""),
    ("  public void print(Graphics g)\n  {\n", """  public void print(Graphics g)
  {
    g = getComponentGraphics(de.jamiga.intuition.peer.IntuiToolkit.paper(g));
"""),
])

# Each component got its font and colour twice, and a table for a property
# that only internal frames have
patch(F, [
    ("""                        cg.setColor(child.getForeground());
                        cg.setFont(child.getFont());
""", """                        if (! (child instanceof JComponent))
                          {
                            cg.setColor(child.getForeground());
                            cg.setFont(child.getFont());
                          }
"""),
    ("    return getClientProperties().get(key);\n", """    return clientProperties == null ? null : clientProperties.get(key);
"""),
])

# From one component to another: adding up the positions is enough as long as
# both are in the same window
patch('javax/swing/SwingUtilities.java', [
    ("""    if (source.isShowing() && destination.isShowing())
""", """    int dx = 0;
    int dy = 0;
    Component from = source;
    while (! (from instanceof Window) && from.getParent() != null)
      {
        dx += from.getX();
        dy += from.getY();
        from = from.getParent();
      }
    Component to = destination;
    while (! (to instanceof Window) && to.getParent() != null)
      {
        dx -= to.getX();
        dy -= to.getY();
        to = to.getParent();
      }
    if (from == to)
      pt.translate(dx, dy);
    else if (source.isShowing() && destination.isShowing())
"""),
])

# The table of the managers of all thread groups is only asked when another
# thread group than the last time wants one
patch('javax/swing/RepaintManager.java', [
    ("""    ThreadGroup threadGroup = Thread.currentThread().getThreadGroup();
    RepaintManager currentManager =
""", """    ThreadGroup threadGroup = Thread.currentThread().getThreadGroup();
    RepaintManager last = lastManager;
    if (last != null && last.group == threadGroup)
      return last;
    RepaintManager currentManager =
"""),
    ("""        currentRepaintManagers.put(threadGroup, currentManager);
      }
""", """        currentRepaintManagers.put(threadGroup, currentManager);
      }
    currentManager.group = threadGroup;
    lastManager = currentManager;
"""),
    ("    currentRepaintManagers.put(threadGroup, manager);\n", """    currentRepaintManagers.put(threadGroup, manager);
    lastManager = null;
"""),
])
end_of('javax/swing/RepaintManager.java', """
  /** The manager that was asked for last, and whose it is */
  private static RepaintManager lastManager;
  private ThreadGroup group;
""")

# doubles again

# One step of the wheel moves by three units, as in the JDK. The increment is
# no signed distance: text components return the same one for both directions
patch('javax/swing/plaf/basic/BasicScrollPaneUI.java', [
("""              delta = scrollable.getScrollableUnitIncrement(
                rect, SwingConstants.VERTICAL, wheel);
""", """              delta = wheel * Math.abs(scrollable.getScrollableUnitIncrement(
                rect, SwingConstants.VERTICAL, wheel));
"""),
("""                  delta = scrollable.getScrollableUnitIncrement(
                     rect, SwingConstants.HORIZONTAL, wheel);
""", """                  delta = wheel * Math.abs(scrollable.getScrollableUnitIncrement(
                     rect, SwingConstants.HORIZONTAL, wheel));
""")])

# The increments of a scroll bar are distances without a sign, as in the JDK:
# who scrolls knows the direction. Classpath wanted the sign from the
# component, but text components and those of programs (the sheet of Jeppers)
# return the same distance for both directions: the upper arrow of the scroll
# bar, a click above its thumb and the keys went down as well.
patch('javax/swing/JScrollBar.java', [
    ('return direction * unitIncrement;', 'return unitIncrement;'),
    ('return direction * blockIncrement;', 'return blockIncrement;'),
])
patch('javax/swing/plaf/basic/BasicScrollBarUI.java', [
    ('+ scrollbar.get%sIncrement(direction));' % k,
     '+ (direction < 0 ? -1 : 1) * scrollbar.get%sIncrement(direction));' % k)
    for k in ('Unit', 'Block')
] + [('int delta = sb.get%sIncrement(-1);' % k, 'int delta = -sb.get%sIncrement(-1);' % k)
     for k in ('Unit', 'Block')])
patch('javax/swing/plaf/basic/BasicScrollPaneUI.java', [
    ('int delta = sb.get%sIncrement(-1);' % k, 'int delta = -sb.get%sIncrement(-1);' % k, 2)
    for k in ('Unit', 'Block')])
patch('javax/swing/JList.java', [
    ('return -nxtBounds.height;', 'return nxtBounds.height;'),
    ('return curBounds.y - topLeft.y;', 'return topLeft.y - curBounds.y;'),
    ('return visibleRect.height * direction;', 'return visibleRect.height;'),
    ('return visibleRect.width * direction;', 'return visibleRect.width;'),
])
patch('javax/swing/JTable.java', [
    ('return visibleRect.height * direction;', 'return visibleRect.height;'),
    ('return visibleRect.width * direction;', 'return visibleRect.width;'),
    ("""    return delta;
    // TODO when scrollng""", """    return Math.abs(delta);
    // TODO when scrollng"""),
])
patch('javax/swing/JTree.java', [
    ("""      delta = direction * rowHeight == 0 ? 20 : rowHeight;
    return delta;
""", """      delta = direction * rowHeight == 0 ? 20 : rowHeight;
    return Math.abs(delta);
"""),
])

# The size of an empty text component can be negative for a moment. That made
# the minimum of the scroll bar negative for good, and then a view smaller
# than the window went to its right end, sometimes.
patch('javax/swing/plaf/basic/BasicScrollPaneUI.java', [
    ("""    JScrollBar hsb = scrollpane.getHorizontalScrollBar();
    hsb.setMaximum(vp.getViewSize().width);
    hsb.setValue(vp.getViewPosition().x);
    hsb.setVisibleAmount(vp.getExtentSize().width);
""", """    JScrollBar hsb = scrollpane.getHorizontalScrollBar();
    int width = Math.max(0, vp.getViewSize().width);
    int x = Math.min(vp.getExtentSize().width, width);
    hsb.setValues(Math.max(0, Math.min(vp.getViewPosition().x, width - x)),
                  x, 0, width);
"""),
    ("""    JScrollBar vsb = scrollpane.getVerticalScrollBar();
    vsb.setMaximum(vp.getViewSize().height);
    vsb.setValue(vp.getViewPosition().y);
    vsb.setVisibleAmount(vp.getExtentSize().height);
""", """    JScrollBar vsb = scrollpane.getVerticalScrollBar();
    int height = Math.max(0, vp.getViewSize().height);
    int y = Math.min(vp.getExtentSize().height, height);
    vsb.setValues(Math.max(0, Math.min(vp.getViewPosition().y, height - y)),
                  y, 0, height);
"""),
])

patch('javax/swing/plaf/basic/BasicScrollBarUI.java', [
    ('Button.getPreferredSize().getWidth();', 'Button.getPreferredSize().width;', 2),
    ('Button.getPreferredSize().getHeight();', 'Button.getPreferredSize().height;', 2),
])

# Dialogs: the pictures of the look and feel, and the titles that the JDK has
patch('javax/swing/plaf/basic/BasicOptionPaneUI.java', [
    ("""    Icon tmp = null;
    switch (messageType)
""", """    Icon tmp = UIManager.getIcon(messageType == JOptionPane.ERROR_MESSAGE ? "OptionPane.errorIcon"
      : messageType == JOptionPane.INFORMATION_MESSAGE ? "OptionPane.informationIcon"
      : messageType == JOptionPane.WARNING_MESSAGE ? "OptionPane.warningIcon"
      : messageType == JOptionPane.QUESTION_MESSAGE ? "OptionPane.questionIcon" : "");
    if (tmp != null)
      return tmp;
    switch (messageType)
"""),
])
patch('javax/swing/JOptionPane.java', [
    ("""    pane.setWantsInput(true);
    JDialog dialog = pane.createDialog(parentComponent, null);""",
     """    pane.setWantsInput(true);
    JDialog dialog = pane.createDialog(parentComponent, "Input");""", 2),
    ('pane.createDialog(null, null)', 'pane.createDialog(null, "Input")', 2),
    ("""    JOptionPane pane = new JOptionPane(message, INFORMATION_MESSAGE);
    JDialog dialog = pane.createDialog(parentComponent, null);""",
     """    JOptionPane pane = new JOptionPane(message, INFORMATION_MESSAGE);
    JDialog dialog = pane.createDialog(parentComponent, "Message");"""),
])

# Internal frames: a title bar for a font of 8 pixels
patch('javax/swing/plaf/basic/BasicInternalFrameTitlePane.java', [
    ('return new Dimension(22, 18);', 'return new Dimension(22, 12);'),
    ('int buttonHeight = height - 4;', 'int buttonHeight = height - 2;'),
    ('      int top = insets.top + 1;\n', '      int top = insets.top;\n'),
])

# getForeground() and getFont() of a component without a parent are never null
# here, so it did not get those of the look and feel
patch('javax/swing/LookAndFeel.java', [
    ('if (f == null || f instanceof UIResource)', 'if (! component.isFontSet() || f instanceof UIResource)'),
    ('if (bg == null || bg instanceof UIResource)', 'if (! c.isBackgroundSet() || bg instanceof UIResource)'),
    ('if (fg == null || fg instanceof UIResource)', 'if (! c.isForegroundSet() || fg instanceof UIResource)'),
])

# File chooser: the requester of the system where it is enough (see
# de.jamiga.swing.FileRequest). The parts of the Swing one are made when
# somebody needs them.
F = 'javax/swing/JFileChooser.java'
patch(F, [
    ('    setFileSystemView(view);\n    updateUI();\n', '    setFileSystemView(view);\n'),
    ('    return (FileChooserUI) ui;\n', """    if (ui == null)
      updateUI();
    return (FileChooserUI) ui;
"""),
    ('choosableFilters.add(getUI().getAcceptAllFileFilter(this));', 'choosableFilters.add(getAcceptAllFileFilter());'),
    ('    return getUI().getAcceptAllFileFilter(this);\n', """    if (acceptAll == null)
      acceptAll = new de.jamiga.swing.FileRequest();
    return acceptAll;
"""),
    ("""    JDialog d = createDialog(parent);

    // FIXME""", """    int answer = de.jamiga.swing.FileRequest.show(this, parent, dialogTitle, false);
    if (answer != de.jamiga.swing.FileRequest.NOT_POSSIBLE)
      return answer;
    JDialog d = createDialog(parent);

    // FIXME"""),
    ("""    JDialog d = createDialog(parent);
    setDialogType(SAVE_DIALOG);
""", """    int answer = de.jamiga.swing.FileRequest.show(this, parent, dialogTitle, true);
    if (answer != de.jamiga.swing.FileRequest.NOT_POSSIBLE)
      return answer;
    JDialog d = createDialog(parent);
    d.setTitle(dialogTitle != null ? dialogTitle : "Save");
    setDialogType(SAVE_DIALOG);
"""),
    ("""    JDialog d = createDialog(parent);
    setApproveButtonText(""", """    int answer = de.jamiga.swing.FileRequest.show(this, parent,
      dialogTitle != null ? dialogTitle : approveButtonText, false);
    if (answer != de.jamiga.swing.FileRequest.NOT_POSSIBLE)
      return answer;
    JDialog d = createDialog(parent);
    d.setTitle(dialogTitle != null ? dialogTitle : approveButtonText);
    setApproveButtonText("""),
    ('    d.setTitle("Open");\n', '    d.setTitle(dialogTitle != null ? dialogTitle : "Open");\n'),
])
end_of(F, """
  private FileFilter acceptAll;

  /** Makes the parts of the file chooser, see getUI() */
  public void addNotify()
  {
    getUI();
    super.addNotify();
  }

  public java.awt.Dimension getPreferredSize()
  {
    getUI();
    return super.getPreferredSize();
  }
""")

# Color chooser: also without a window of the program, and null when the user
# does not want the color
patch('javax/swing/JColorChooser.java', [
    ("""    parent = SwingUtilities.getAncestorOfClass(Dialog.class, c);
    return parent;
""", """    parent = SwingUtilities.getAncestorOfClass(Dialog.class, c);
    if (parent == null)
      parent = SwingUtilities.getOwnerFrame(null);
    return parent;
"""),
    ("    JColorChooser choose = new JColorChooser(initial);\n", """    final JColorChooser choose = new JColorChooser(initial);
    final Color[] answer = new Color[1];
"""),
    ("    JDialog dialog = createDialog(component, title, true, choose, null, null);\n",
     """    JDialog dialog = createDialog(component, title, true, choose, new ActionListener()
      {
        public void actionPerformed(ActionEvent e)
        {
          answer[0] = choose.getColor();
        }
      }, null);
"""),
    ("""    dialog.show();

    return choose.getColor();""", """    dialog.show();

    return answer[0];"""),
])

# Enter in a dialog: the button with the focus is the default button, else
# the first one of the dialog, as in the JDK
patch('javax/swing/plaf/basic/BasicButtonListener.java', [
    ("""        if (button.isFocusPainted())
          button.repaint();   
      }
  }
  
  public void focusLost""", """        if (button.isFocusPainted())
          button.repaint();   
        JRootPane root = button.getRootPane();
        if (root != null && button instanceof JButton
            && ((JButton) button).isDefaultCapable())
          {
            root.putClientProperty("focusDefaultButton", Boolean.TRUE);
            root.setDefaultButton((JButton) button);
            root.putClientProperty("focusDefaultButton", null);
          }
      }
  }
  
  public void focusLost"""),
    ("""        if (button.isFocusPainted())
          button.repaint();   
      }
  }
  
  public void installKeyboardActions""", """        if (button.isFocusPainted())
          button.repaint();   
        JRootPane root = button.getRootPane();
        if (root != null && root.getDefaultButton() == button)
          root.setDefaultButton((JButton) root.getClientProperty("firstDefaultButton"));
      }
  }
  
  public void installKeyboardActions"""),
])
patch('javax/swing/plaf/basic/BasicButtonListener.java', [
    ('import javax.swing.JComponent;\n', 'import javax.swing.JButton;\nimport javax.swing.JComponent;\nimport javax.swing.JRootPane;\n'),
])
# (what the program sets last is the button to go back to)
patch('javax/swing/JRootPane.java', [
    ("""  public void setDefaultButton(JButton newButton)
  {
""", """  public void setDefaultButton(JButton newButton)
  {
    if (getClientProperty("focusDefaultButton") == null
        && (newButton == null || newButton.isDefaultCapable()))
      putClientProperty("firstDefaultButton", newButton);
"""),
])
patch('javax/swing/JOptionPane.java', [
    ("""    dialog.setLocationRelativeTo(parentComponent);

    addPropertyChangeListener(new ValuePropertyHandler(dialog));
""", """    dialog.setLocationRelativeTo(parentComponent);
    dialog.addWindowListener(new java.awt.event.WindowAdapter()
      {
        public void windowOpened(java.awt.event.WindowEvent e)
        {
          selectInitialValue();
        }
      });

    addPropertyChangeListener(new ValuePropertyHandler(dialog));
"""),
])
patch('javax/swing/plaf/basic/BasicOptionPaneUI.java', [
    ("""  public void selectInitialValue(JOptionPane op)
  {
""", """  public void selectInitialValue(JOptionPane op)
  {
    javax.swing.JRootPane root = op.getRootPane();
    if (root != null && initialFocusComponent instanceof JButton)
      root.setDefaultButton((JButton) initialFocusComponent);
"""),
])

# Labels, buttons and tool tips with <html>, see de.jamiga.swing.HtmlText
patch('javax/swing/SwingUtilities.java', [
    ("""    else
      {
        int fromIndex = 0;
        textR.width = fm.stringWidth(text);
""", """    else if (de.jamiga.swing.HtmlText.is(text))
      {
        de.jamiga.swing.HtmlText html = de.jamiga.swing.HtmlText.get(text);
        textR.width = html.getWidth(fm);
        textR.height = html.getHeight(fm);
      }
    else
      {
        int fromIndex = 0;
        textR.width = fm.stringWidth(text);
"""),
])
s = read('javax/swing/plaf/basic/BasicLabelUI.java')
s = s.replace('BasicHTML.updateRenderer(c, c.getText());', '').replace('BasicHTML.updateRenderer(l, text);', '')
write('javax/swing/plaf/basic/BasicLabelUI.java', s)
patch('javax/swing/plaf/basic/BasicLabelUI.java', [
    ("""  /**
   * These fields hold the rectangles for the whole label,
   * the icon and the text.
   */
""", ""),
])
patch('javax/swing/RepaintManager.java', [
    ("    component.computeVisibleRect(rectCache);\n", "    Rectangle rectCache = new Rectangle();\n    component.computeVisibleRect(rectCache);\n"),
])
# One object paints all labels, and each window has a thread of its own: the
# places of icon and text must not be shared
patch('javax/swing/plaf/basic/BasicLabelUI.java', [
    ("""  private Rectangle vr;
  private Rectangle ir;
  private Rectangle tr;
""", ""),
    ("""    vr = new Rectangle();
    ir = new Rectangle();
    tr = new Rectangle();
""", ""),
    ("""    layoutCL(lab, fm, lab.getText(), lab.getIcon(), vr, ir, tr);
""", """    Rectangle ir = new Rectangle();
    Rectangle tr = new Rectangle();
    layoutCL(lab, fm, lab.getText(), lab.getIcon(), new Rectangle(), ir, tr);
"""),
    ("""    vr = SwingUtilities.calculateInnerArea(c, vr);
""", """    Rectangle vr = SwingUtilities.calculateInnerArea(c, new Rectangle());
    Rectangle ir = new Rectangle();
    Rectangle tr = new Rectangle();
"""),
])
patch('javax/swing/plaf/basic/BasicLabelUI.java', [
    ("""            if (b.isEnabled())
              paintEnabledText""", """            if (de.jamiga.swing.HtmlText.is(text))
              {
                g.setColor(b.isEnabled() ? b.getForeground() : javax.swing.UIManager.getColor("Label.disabledForeground"));
                de.jamiga.swing.HtmlText.get(text).paint(g, fm, tr.x, tr.y);
              }
            else if (b.isEnabled())
              paintEnabledText"""),
])
patch('javax/swing/plaf/basic/BasicButtonUI.java', [
    ("""    g.setFont(f);
    FontMetrics fm = g.getFontMetrics(f);

    if (b.isEnabled())
""", """    g.setFont(f);
    FontMetrics fm = g.getFontMetrics(f);

    if (de.jamiga.swing.HtmlText.is(text))
      {
        g.setColor(b.isEnabled() ? b.getForeground()
                   : UIManager.getColor(getPropertyPrefix() + "disabledText"));
        de.jamiga.swing.HtmlText.get(text).paint(g, fm, textRect.x, textRect.y);
      }
    else if (b.isEnabled())
"""),
])
patch('javax/swing/plaf/basic/BasicToolTipUI.java', [
    ("""    g.setColor(Color.BLACK);

    g.drawString(text, vr.x, vr.y + ascent); 
""", """    g.setColor(tip.getForeground());

    if (de.jamiga.swing.HtmlText.is(text))
      de.jamiga.swing.HtmlText.get(text).paint(g, fm, vr.x, vr.y);
    else
      g.drawString(text, vr.x, vr.y + ascent);
"""),
])

# Paths without a slash, and a Graphics before there is a window
patch('javax/swing/plaf/basic/BasicFileChooserUI.java', [
    ('parentPath = path.toString().substring(path.toString().lastIndexOf("/"));',
     'parentPath = path.toString().substring(Math.max(0, path.toString().lastIndexOf("/")));'),
])
patch('javax/swing/colorchooser/DefaultPreviewPanel.java', [
    ("""    Graphics g = getGraphics();
    FontMetrics fm = g.getFontMetrics();
    g.dispose();

    int strWidth = fm.stringWidth(sample);
    int strHeight = fm.getHeight();

    int h1 = (strHeight""", """    FontMetrics fm = getFontMetrics(getFont());

    int strWidth = fm.stringWidth(sample);
    int strHeight = fm.getHeight();

    int h1 = (strHeight"""),
])
patch('javax/swing/JFileChooser.java', [
    ("      name = getUI().getFileView(this).getName(f);\n", """      name = getUI().getFileView(this).getName(f);
    // a volume
    if (f != null && (name == null || name.length() == 0))
      name = f.getPath();
"""),
])
patch('javax/swing/filechooser/UnixFileSystemView.java', [
    ('name = path.substring(path.lastIndexOf(File.separator) + 1);', 'name = new File(path).getName();'),
])

# The button for opening or saving: a folder can be the answer if the program
# asked for one, a name typed by the user counts more than the selected file,
# and a name without a selection was lost
s = read('javax/swing/plaf/basic/BasicFileChooserUI.java')
a = s.index('      Object obj = null;\n      if (parentPath != null)')
b = s.index('  /**\n   * Provides presentation information about files and directories.', a)
s = s[:a] + """      boolean folders = filechooser.isDirectorySelectionEnabled();
      File selected = filechooser.getSelectedFile();
      String name = getFileName();
      File f = selected;
      if (name == null || name.trim().length() == 0)
        {
          if (f == null && folders)
            f = filechooser.getCurrentDirectory();
        }
      else if (selected == null
               || (! name.equals(selected.getName())
                   && ! name.equals(selected.getPath())
                   && (folders || ! filechooser.isTraversable(selected))))
        {
          f = new File(name);
          if (! f.isAbsolute())
            f = new File(filechooser.getCurrentDirectory(), name);
        }
      if (f == null)
        return;
      if (! folders && filechooser.isTraversable(f))
        {
          filechooser.setCurrentDirectory(f);
          filechooser.rescanCurrentDirectory();
        }
      else
        {
          filechooser.setSelectedFile(f);
          filechooser.approveSelection();
          closeDialog();
        }
    }
  }

""" + s[b:]
write('javax/swing/plaf/basic/BasicFileChooserUI.java', s)
# A drawer that cannot be read is empty; and read it once, not twice (slow on
# floppies, and it could be gone the second time)
patch('javax/swing/filechooser/FileSystemView.java', [
    ("""    if (dir == null || dir.listFiles() == null)
      return null;
    File[] files = dir.listFiles();
""", """    File[] files = dir == null ? null : dir.listFiles();
    if (files == null)
      return new File[0];
"""),
])
# The box above the list was empty until the user changed the folder
patch('javax/swing/plaf/metal/MetalFileChooserUI.java', [
    ('    directoryComboBox = new JComboBox(directoryModel);\n',
     '    directoryModel.setSelectedItem(fc.getCurrentDirectory());\n'
     '    directoryComboBox = new JComboBox(directoryModel);\n'),
])
patch('javax/swing/plaf/basic/BasicFileChooserUI.java', [
    ('MetalIconFactory.getTreeComputerIcon()', 'defaults.getIcon("FileView.computerIcon")'),
    ('new MetalIconFactory.TreeFolderIcon()', 'defaults.getIcon("FileView.directoryIcon")'),
    ('new MetalIconFactory.TreeLeafIcon()', 'defaults.getIcon("FileView.fileIcon")'),
    ('MetalIconFactory.getTreeFloppyDriveIcon()', 'defaults.getIcon("FileView.floppyDriveIcon")'),
    ('MetalIconFactory.getTreeHardDriveIcon()', 'defaults.getIcon("FileView.hardDriveIcon")'),
])

# The selected value need not be one of the list
patch('javax/swing/plaf/basic/BasicComboBoxUI.java', [
    ('    if (comboBox.getSelectedIndex() != -1)\n      {\n        Component comp;', '    if (currentValue != null)\n      {\n        Component comp;'),
    ("""    if (comboBox.isEnabled())
      g.setColor(UIManager.getColor("UIManager.background"));
    else
      g.setColor(UIManager.getColor("UIManager.disabledBackground"));
""", """    g.setColor(comboBox.getBackground());
"""),
])

patch('javax/swing/plaf/basic/BasicComboPopup.java', [
    ("""    list.ensureIndexIsVisible(list.getSelectedIndex());
    setLightWeightPopupEnabled(comboBox.isLightWeightPopupEnabled());
    show(comboBox, bounds.x, bounds.y);
""", """    setLightWeightPopupEnabled(comboBox.isLightWeightPopupEnabled());
    show(comboBox, bounds.x, bounds.y);
    if (list.getSelectedIndex() >= 0)
      list.ensureIndexIsVisible(list.getSelectedIndex());
"""),
])

# Something put into a visible window (popup, menu, tooltip, the editor of a
# table) is not always followed by a validate() of the window, only of itself.
# Without a peer it is not showing: not painted, and it cannot get the focus.
end_of('javax/swing/JComponent.java', """
  protected void addImpl(Component comp, Object constraints, int index)
  {
    super.addImpl(comp, constraints, index);
    if (getPeer() != null && comp.getPeer() == null)
      comp.addNotify();
  }
""")

# The user widens a column of a table: the others gave more than they have
# and were pushed out of the table; one mode took the wrong column
s = read('javax/swing/JTable.java')
a = s.index('  /**\n   * This distributes the superfluous width in a table evenly on its columns.')
b = s.index('  /**\n   * Get the left boundary of the rectangle which changes during the column', a)
s = s[:a] + """  /**
   * Sets the widths of all columns. While the user changes the width of one,
   * the others give or take the difference, depending on the auto resize
   * mode; otherwise the preferred widths are made to fit into the table.
   */
  public void doLayout()
  {
    int n = getColumnCount();
    if (n < 1)
      return;

    TableColumn resized = tableHeader == null ? null
                                              : tableHeader.getResizingColumn();
    int[] w = new int[n];
    int r = -1;
    int rest = getWidth();
    for (int i = 0; i < n; i++)
      {
        TableColumn c = columnModel.getColumn(i);
        if (c == resized)
          r = i;
        w[i] = resized == null || c == resized
               || autoResizeMode == AUTO_RESIZE_OFF ? c.getPreferredWidth()
                                                    : c.getWidth();
        rest -= w[i];
      }

    if (r < 0)
      spread(w, 0, n, -1, rest);
    else if (autoResizeMode != AUTO_RESIZE_OFF
             // a table that wants to fill its place all the same
             || (rest > 0 && getScrollableTracksViewportWidth()))
      {
        int from = r + 1;
        int to = n;
        if (autoResizeMode == AUTO_RESIZE_ALL_COLUMNS)
          from = 0;
        else if (autoResizeMode == AUTO_RESIZE_LAST_COLUMN)
          from = n - 1;
        else if (autoResizeMode == AUTO_RESIZE_NEXT_COLUMN)
          to = Math.min(n, from + 1);
        // What the others cannot give the column does not get
        w[r] += spread(w, from, to, r, rest);
      }
    for (int i = 0; i < n; i++)
      columnModel.getColumn(i).setWidth(w[i]);

    if (editorComp != null)
      moveToCellBeingEdited(editorComp);

    int leftBoundary = getLeftResizingBoundary();
    int width = getWidth() - leftBoundary;
    repaint(leftBoundary, 0, width, getHeight());
    if (tableHeader != null)
      tableHeader.repaint(leftBoundary, 0, width, tableHeader.getHeight());
  }

  /**
   * Shares out pixels (or takes them, when rest is negative) evenly between
   * the columns from to to - 1, except one, within their limits.
   *
   * @return what is left because all columns are at their limits
   */
  private int spread(int[] w, int from, int to, int except, int rest)
  {
    while (rest != 0)
      {
        int n = 0;
        for (int i = from; i < to; i++)
          if (i != except && w[i] != limit(i, rest))
            n++;
        if (n == 0)
          break;
        for (int i = from; i < to; i++)
          {
            int limit = limit(i, rest);
            if (i == except || rest == 0 || w[i] == limit)
              continue;
            int share = rest / Math.max(1, n--);
            int most = limit - w[i];
            if (rest > 0 ? share > most : share < most)
              share = most;
            w[i] += share;
            rest -= share;
          }
      }
    return rest;
  }

  private int limit(int column, int rest)
  {
    TableColumn c = columnModel.getColumn(column);
    return rest > 0 ? c.getMaxWidth() : c.getMinWidth();
  }

""" + s[b:]
write('javax/swing/JTable.java', s)
patch('javax/swing/plaf/basic/BasicTableHeaderUI.java', [
    ('import javax.swing.JComponent;\n', 'import javax.swing.JComponent;\nimport javax.swing.JTable;\n'),
    # The preferred width of the table counts from the start of the change on
    ("""              resizingColumn.setPreferredWidth(resizingColumn.getWidth());
              return;
""", """              keepWidths();
              return;
"""),
    ("""      TableColumnModel model = header.getColumnModel();
      int n = model.getColumnCount();
      if (n > 2)
        {
          TableColumn c;
          for (int i = 0; i < n; i++)
            {
              c = model.getColumn(i);
              c.setPreferredWidth(c.getWidth());
            }
        }
      header.setResizingColumn(null);
""", """      keepWidths();
      header.setResizingColumn(null);
"""),
    ("""    /**
     * Stop resizing session.
     */
""", """    private void keepWidths()
    {
      TableColumnModel model = header.getColumnModel();
      for (int i = 0; i < model.getColumnCount(); i++)
        {
          TableColumn c = model.getColumn(i);
          c.setPreferredWidth(c.getWidth());
        }
    }

    /**
     * Stop resizing session.
     */
"""),
    # A table that does not fill its place has a right edge to move too
    ("""          Scan: for (int i = 0; i < n - 1; i++)
""", """          if (header.getTable() == null || header.getTable()
              .getAutoResizeMode() != JTable.AUTO_RESIZE_OFF)
            n--;
          Scan: for (int i = 0; i < n; i++)
"""),
])

# Nobody heard that a column has another width: the scroll bar of the table
# stayed as it was
patch('javax/swing/table/DefaultTableColumnModel.java', [
    ("""    if (event.getPropertyName().equals("width"))
	  invalidateWidthCache(); 
""", """    String name = event.getPropertyName();
    if (name.equals("width") || name.equals("preferredWidth"))
      {
        invalidateWidthCache();
        fireColumnMarginChanged();
      }
"""),
])

# No scroll bar for what always gets the size of the place it is in (tables,
# texts that wrap), as in the JDK
patch('javax/swing/ScrollPaneLayout.java', [
    ("""    boolean showVsb = 
      (vsb != null)
""", """    Scrollable fits = view instanceof Scrollable ? (Scrollable) view : null;
    if (fits != null && fits.getScrollableTracksViewportHeight())
      viewSize.height = 0;

    boolean showVsb = 
      (vsb != null)
"""),
    ("""    boolean showHsb = 
      (hsb != null)
""", """    if (fits != null)
      {
        // It may decide by the width it will have
        if (viewport.getWidth() != x4 - x2 - vsWidth)
          viewport.setSize(x4 - x2 - vsWidth, viewport.getHeight());
        if (fits.getScrollableTracksViewportWidth())
          viewSize.width = 0;
      }

    boolean showHsb = 
      (hsb != null)
"""),
])

# A key without a key code (+ - = and the umlauts; IntuiWindowPeer): pressing
# and releasing it gives a stroke without a character that counts as typed.
# Such a stroke must not run the default action, which inserts the character
# of the event: it came three times.
patch('javax/swing/text/JTextComponent.java', [
    ("          if (mapped == null && ks.getKeyEventType() == KeyEvent.KEY_TYPED)\n",
     "          if (mapped == null && ks.getKeyEventType() == KeyEvent.KEY_TYPED\n"
     "              && ks.getKeyChar() != KeyEvent.CHAR_UNDEFINED)\n"),
])
# A repaint can come before the window is open; opening it paints everything
patch('javax/swing/JComponent.java', [
    ("""    Graphics g = getGraphics();
    Graphics g2 = getComponentGraphics(g);
""", """    Graphics g = getGraphics();
    if (g == null)
      return;
    Graphics g2 = getComponentGraphics(g);
"""),
])
# After updateUI() the old UI still listened to the text and threw a
# NullPointerException at each change
patch('javax/swing/plaf/basic/BasicTextUI.java', [
    ("""    uninstallKeyboardActions();

    textComponent = null;
""", """    uninstallKeyboardActions();

    textComponent.removePropertyChangeListener(updateHandler);
    Document doc = textComponent.getDocument();
    if (doc != null)
      doc.removeDocumentListener(documentHandler);

    textComponent = null;
"""),
])

# A window with pack() can be larger than the screen (most programs were
# written for much larger ones), and Intuition limits it: what is at the
# bottom could not be reached. If the content cannot be made that small, it
# goes into a scroll pane; getContentPane() still returns the content.
patch('javax/swing/JRootPane.java', [
    ('import java.awt.Rectangle;\n', 'import java.awt.Rectangle;\nimport java.awt.Window;\n'),
    ("      getContentPane().setBounds(contentPaneBounds);\n",
     "      (scroller != null ? scroller : getContentPane()).setBounds(contentPaneBounds);\n"),
    ("        if (contentPane != null && contentPane.getParent() == layeredPane)\n",
     "        setScrolling(false);\n        if (contentPane != null && contentPane.getParent() == layeredPane)\n"),
    ("    if (layeredPane != null)\n      remove(layeredPane);\n",
     "    setScrolling(false);\n    if (layeredPane != null)\n      remove(layeredPane);\n"),
])
end_of('javax/swing/JRootPane.java', """
  /** Around the content pane when that is too large for the screen, or null */
  private JScrollPane scroller;

  private void setScrolling(boolean on)
  {
    if (on == (scroller != null))
      return;
    // A button that leaves its window is no longer the default button
    JButton button = getDefaultButton();
    if (on)
      {
        layeredPane.remove(contentPane);
        scroller = new JScrollPane(contentPane);
        scroller.setBorder(null);
        scroller.getVerticalScrollBar().setUnitIncrement(16);
        scroller.getHorizontalScrollBar().setUnitIncrement(16);
        Dimension screen = getToolkit().getScreenSize();
        scroller.getVerticalScrollBar().setBlockIncrement(screen.height / 2);
        scroller.getHorizontalScrollBar().setBlockIncrement(screen.width / 2);
        layeredPane.add(scroller, JLayeredPane.FRAME_CONTENT_LAYER);
      }
    else
      {
        JScrollPane s = scroller;
        scroller = null;
        layeredPane.remove(s);
        s.setViewportView(null);
        layeredPane.add(contentPane, JLayeredPane.FRAME_CONTENT_LAYER);
      }
    setDefaultButton(button);
  }

  /** After pack() of the window: makes it fit on the screen */
  void fitToScreen(Window w)
  {
    Dimension size = w.getSize();
    Dimension screen = w.getToolkit().getScreenSize();
    boolean high = size.height > screen.height;
    boolean wide = size.width > screen.width;
    boolean scroll = false;
    if (high || wide)
      {
        // Lists, tables and texts scroll themselves and can be smaller
        Dimension pref = getContentPane().getPreferredSize();
        Dimension min = contentPane.getMinimumSize();
        scroll = size.height - pref.height + min.height > screen.height
                 || size.width - pref.width + min.width > screen.width;
      }
    else if (scroller == null)
      return;

    setScrolling(scroll);
    if (scroll)
      {
        if (high)
          size.width += scroller.getVerticalScrollBar().getPreferredSize().width;
        if (wide)
          size.height += scroller.getHorizontalScrollBar().getPreferredSize().height;
      }
    w.setSize(Math.min(size.width, screen.width),
              Math.min(size.height, screen.height));
    w.validate();
  }
""")
for f in ('JFrame', 'JDialog'):
    end_of('javax/swing/' + f + '.java', """
  public void pack()
  {
    super.pack();
    getRootPane().fitToScreen(this);
  }
""")

# ---------------------------------------------------------------- speed
#
# What a click or a key does many times over. Measured with
# JAMIGAPROF=tree (ci/samples.py) on the example Adressen.

# These only called the ones of Component
s = read('javax/swing/JComponent.java')
for m in ('X', 'Y', 'Width', 'Height'):
    code = '  public int get%s()\n  {\n    return super.get%s();\n  }\n' % (m, m)
    assert s.count(code) == 1, m
    s = s.replace(code, '')
write('javax/swing/JComponent.java', s)

patch('javax/swing/JComponent.java', [
    # From here up to the window, in one loop and without new objects
    ("""    Component c = getParent();
    if (c != null && c instanceof JComponent)
      {
        ((JComponent) c).computeVisibleRect(rect);
        rect.translate(-getX(), -getY());
        rect = SwingUtilities.computeIntersection(0, 0, getWidth(),
                                                  getHeight(), rect);
      }
    else
      rect.setRect(0, 0, getWidth(), getHeight());
""", """    int x1 = 0, y1 = 0, x2 = getWidth(), y2 = getHeight();
    // The upper left corner of c, seen from here
    int x = 0, y = 0;
    Component c = this;
    while (true)
      {
        Component p = c.getParent();
        if (! (p instanceof JComponent))
          break;
        x -= c.getX();
        y -= c.getY();
        int right = x + p.getWidth(), bottom = y + p.getHeight();
        if (x > x1)
          x1 = x;
        if (y > y1)
          y1 = y;
        if (right < x2)
          x2 = right;
        if (bottom < y2)
          y2 = bottom;
        c = p;
      }
    if (x1 >= x2 || y1 >= y2)
      x1 = y1 = x2 = y2 = 0;
    rect.x = x1;
    rect.y = y1;
    rect.width = x2 - x1;
    rect.height = y2 - y1;
"""),
    # The Graphics of the window, moved here in one step
    ("""  public Graphics getGraphics()
  {
    return super.getGraphics();
  }
""", """  public Graphics getGraphics()
  {
    if (! isDisplayable())
      return null;
    int x = 0, y = 0;
    Component c = this;
    while (c instanceof JComponent)
      {
        x += c.getX();
        y += c.getY();
        c = c.getParent();
      }
    Graphics g = c == null ? null : c.getGraphics();
    if (g != null)
      {
        g.translate(x, y);
        g.setClip(0, 0, getWidth(), getHeight());
      }
    return g;
  }
"""),
    # Only components with such bindings have to do with the KeyboardManager
    ("""    KeyboardManager km = KeyboardManager.getManager();
    km.clearBindingsForComp(this);
    km.registerEntireMap((ComponentInputMap)
                         this.getInputMap(WHEN_IN_FOCUSED_WINDOW));
    super.addNotify();
""", """    if (inputMap_whenInFocusedWindow != null)
      {
        KeyboardManager km = KeyboardManager.getManager();
        km.clearBindingsForComp(this);
        km.registerEntireMap(inputMap_whenInFocusedWindow);
      }
    enableEvents(AWTEvent.KEY_EVENT_MASK);
    super.addNotify();
"""),
    ("""    KeyboardManager.getManager().clearBindingsForComp(this);
""", """    if (inputMap_whenInFocusedWindow != null)
      KeyboardManager.getManager().clearBindingsForComp(this);
"""),
    # Looking for a key needs no new empty map
    ("        InputMap map = getInputMap(condition);\n", """        InputMap map = condition == WHEN_FOCUSED ? inputMap_whenFocused
          : condition == WHEN_ANCESTOR_OF_FOCUSED_COMPONENT
          ? inputMap_whenAncestorOfFocused : inputMap_whenInFocusedWindow;
"""),
])

patch('java/awt/Component.java', [
    ("""    newEventsOnly = true;
    enableEventsImpl(eventsToEnable);
""", """    newEventsOnly = true;
    if ((eventMask & eventsToEnable) != eventsToEnable)
      enableEventsImpl(eventsToEnable);
"""),
    ("""    if (! visible || peer == null)
      return false;

    return parent == null ? true : parent.isShowing();
""", """    Component c = this;
    // (Window has one of its own)
    while (c.visible && c.peer != null)
      {
        if (c.parent == null)
          return true;
        c = c.parent;
        if (c instanceof Window)
          return c.isShowing();
      }
    return false;
"""),
])

# Two regions of a component that lie far apart (the old and the new row of
# a table) are painted one by one, and what is dirty already costs nothing
patch('javax/swing/RepaintManager.java', [
    ("  private HashMap dirtyComponentsWork;\n", """  private HashMap dirtyComponentsWork;

  /** A second region of some of the dirtyComponents, away from the first */
  private HashMap dirtyApart = new HashMap();
"""),
    ("""    if (w <= 0 || h <= 0 || !component.isShowing())
      return;

    Component parent = component.getParent();
    
""", """    if (w <= 0 || h <= 0)
      return;
    if (x < 0)
      {
        w += x;
        x = 0;
      }
    if (y < 0)
      {
        h += y;
        y = 0;
      }
    w = Math.min(w, component.getWidth() - x);
    h = Math.min(h, component.getHeight() - y);
    if (w <= 0 || h <= 0)
      return;
    Rectangle old = (Rectangle) dirtyComponents.get(component);
    if (old != null && x >= old.x && y >= old.y
        && x + w <= old.x + old.width && y + h <= old.y + old.height)
      return;
    if (! component.isShowing())
      return;

"""),
    ("""        if (dirtyComponents.containsKey(component))
          {
            SwingUtilities.computeUnion(rectCache.x, rectCache.y,
                                        rectCache.width, rectCache.height,
                                   (Rectangle) dirtyComponents.get(component));
          }
""", """        if (old != null)
          {
            Rectangle apart = (Rectangle) dirtyApart.get(component);
            if (apart != null)
              {
                // To the one that grows less
                if (growth(apart, rectCache) < growth(old, rectCache))
                  old = apart;
              }
            else if (growth(old, rectCache)
                     > 2 * rectCache.width * rectCache.height)
              {
                synchronized (dirtyComponents)
                  {
                    dirtyApart.put(component, rectCache.getBounds());
                  }
                old = null;
              }
            if (old != null)
              SwingUtilities.computeUnion(rectCache.x, rectCache.y,
                                          rectCache.width, rectCache.height,
                                          old);
          }
"""),
    ("""    if (dirty == null)
      dirty = new Rectangle();
    return dirty;
""", """    if (dirty == null)
      dirty = new Rectangle();
    Rectangle apart = (Rectangle) dirtyApart.get(component);
    return apart == null ? dirty : dirty.union(apart);
"""),
    ("""        dirtyComponents.remove(component);
""", """        dirtyComponents.remove(component);
        dirtyApart.remove(component);
"""),
    ("""        dirtyComponentsWork = swap;
      }
""", """        dirtyComponentsWork = swap;
        if (dirtyApart.size() > 0)
          {
            apart = dirtyApart;
            dirtyApart = new HashMap();
          }
      }

    // A second region counts only if nothing around the component is painted
    if (apart != null)
      for (Iterator i = apart.entrySet().iterator(); i.hasNext();)
        {
          Map.Entry e = (Map.Entry) i.next();
          Component c = (Component) e.getKey();
          while ((c = c.getParent()) instanceof JComponent)
            if (dirtyComponentsWork.containsKey(c))
              {
                Rectangle r = (Rectangle) e.getValue();
                SwingUtilities.computeUnion(r.x, r.y, r.width, r.height,
                                            (Rectangle) dirtyComponentsWork
                                            .get(e.getKey()));
                i.remove();
                break;
              }
        }
"""),
    ("""    // Swap dirtyRegions with dirtyRegionsWork to avoid locking.
""", """    HashMap apart = null;
    // Swap dirtyRegions with dirtyRegionsWork to avoid locking.
"""),
    ("""        comp.paintImmediately(damaged);
      }
""", """        comp.paintImmediately(damaged);
        damaged = apart == null ? null : (Rectangle) apart.get(comp);
        if (damaged != null)
          comp.paintImmediately(damaged);
        // A scrolled viewport only moved its old picture: what is dirty in
        // it (the old and the new row of a table) is still to be painted
        if (comp instanceof JViewport && ((JViewport) comp).moved)
          for (Iterator j = dirtyComponentsWork.entrySet().iterator();
               j.hasNext();)
            {
              Map.Entry e = (Map.Entry) j.next();
              JComponent c = (JComponent) e.getKey();
              if (SwingUtilities.isDescendingFrom(c, comp))
                c.paintImmediately((Rectangle) e.getValue());
            }
      }
"""),
])
end_of('javax/swing/RepaintManager.java', """
  /** How many pixels more r has when it covers s too */
  private static int growth(Rectangle r, Rectangle s)
  {
    int w = Math.max(r.x + r.width, s.x + s.width) - Math.min(r.x, s.x);
    int h = Math.max(r.y + r.height, s.y + s.height) - Math.min(r.y, s.y);
    return w * h - r.width * r.height;
  }
""")

patch('javax/swing/JViewport.java', [
    ("""  void paintBlit(Graphics g)
  {
""", """  void paintBlit(Graphics g)
  {
    moved = false;
"""),
    # A component that is moved is dirty as a whole, but the viewport takes
    # care of that: only what was dirty before counts
    ("""        Point q = new Point(-p.x, -p.y);
        view.setLocation(q);
""", """        JComponent v = view instanceof JComponent ? (JComponent) view : null;
        RepaintManager m = RepaintManager.currentManager(this);
        Rectangle dirty = v == null ? null
                                    : new Rectangle(m.getDirtyRegion(v));
        view.setLocation(-p.x, -p.y);
        if (v != null)
          {
            m.markCompletelyClean(v);
            m.addDirtyRegion(v, dirty.x, dirty.y, dirty.width, dirty.height);
          }
"""),
    ("""    if (canBlit && isPaintRoot)
      {
""", """    if (canBlit && isPaintRoot)
      {
        moved = true;
"""),
])
end_of('javax/swing/JViewport.java', """
  /** The last paint moved the old picture and painted only the new part */
  boolean moved;
""")

# Key bindings: menus make theirs again each time they open
patch('javax/swing/InputMap.java', [
    ("""    Set set = new HashSet();

    if (parent != null)
      {
        Object[] parentKeys = parent.allKeys();
        if (parentKeys != null)
          set.addAll(Arrays.asList(parentKeys));
      }
""", """    KeyStroke[] parentKeys = parent == null ? null : parent.allKeys();
    if (inputMap == null || inputMap.size() == 0)
      return parentKeys;
    if (parentKeys == null)
      return keys();

    Set set = new HashSet();
    set.addAll(Arrays.asList(parentKeys));
"""),
])

patch('javax/swing/KeyboardManager.java', [
    ("""    Enumeration keys = keyToComponent.keys();
    Object temp;

    // Iterate through the keys and remove any key whose value is comp
    while (keys.hasMoreElements())
      {
        temp = keys.nextElement();
        if (comp == (JComponent)keyToComponent.get(temp))
          keyToComponent.remove(temp);          
      }
""", """    for (Iterator i = keyToComponent.values().iterator(); i.hasNext();)
      if (i.next() == comp)
        i.remove();
"""),
    ("""    KeyStroke[] keys = map.allKeys();
    if (keys == null)
      return;
""", ""),
    ("""    for (int i = 0; i < keys.length; i++)
      keyToComponent.put(keys[i], comp);
""", """    for (InputMap m = map; m != null; m = m.getParent())
      {
        KeyStroke[] keys = m.keys();
        for (int i = 0; keys != null && i < keys.length; i++)
          keyToComponent.put(keys[i], comp);
      }
"""),
    ("""    Enumeration keys = keyToComponent.keys();
    JComponent target""", "    JComponent target"),
    ("import java.util.Enumeration;\n", ""),
    ("import java.util.Hashtable;\n", "import java.util.Hashtable;\nimport java.util.Iterator;\n"),
])

patch('javax/swing/plaf/basic/BasicPopupMenuUI.java', [
    ("""    InputMap inputMap = LookAndFeel.makeComponentInputMap(popupMenu, bindings);
""", """    if (keys == null || keysFrom != bindings)
      {
        keys = LookAndFeel.makeComponentInputMap(popupMenu, bindings);
        keysFrom = bindings;
      }
    InputMap inputMap = keys;
"""),
])
end_of('javax/swing/plaf/basic/BasicPopupMenuUI.java', """
  /** What installKeyboardActionsImpl() made the last time, and from what */
  private InputMap keys;
  private Object[] keysFrom;
""")

s = read('javax/swing/KeyStroke.java')
a = s.index('  public static KeyStroke getKeyStroke(String str)')
b = s.index('  {\n', a) + 4
s = s[:b] + """    // (programs ask for the key of a menu item that has none)
    if (str == null)
      return null;
    KeyStroke known = (KeyStroke) strokes.get(str);
    if (known == null)
      {
        known = parse(str);
        if (known != null)
          strokes.put(str, known);
      }
    return known;
  }

  /** What getKeyStroke(String) returned: each menu asks for the same ones */
  private static final java.util.Hashtable strokes = new java.util.Hashtable();

  private static KeyStroke parse(String str)
  {
""" + s[b:]
write('javax/swing/KeyStroke.java', s)

# Only the thumb moves
patch('javax/swing/plaf/basic/BasicScrollBarUI.java', [
    ("""      calculatePreferredSize();
      updateThumbRect();
      scrollbar.repaint();
""", """      Rectangle t = thumbRect;
      int x = t.x, y = t.y, right = x + t.width, bottom = y + t.height;
      updateThumbRect();
      if (x == t.x && y == t.y && right == x + t.width
          && bottom == y + t.height)
        return;
      x = Math.min(x, t.x);
      y = Math.min(y, t.y);
      // The Metal look draws a shadow one point below the thumb
      scrollbar.repaint(x, y, Math.max(right, t.x + t.width) - x + 1,
                        Math.max(bottom, t.y + t.height) - y + 1);
"""),
])

# Listeners get the value that the model has, not the one asked for: one line
# above the top was -1, and the output window of NetBeans became empty
patch('javax/swing/JScrollBar.java', [
    ("""      model.setValue(value);
      fireAdjustmentValueChanged(AdjustmentEvent.ADJUSTMENT_VALUE_CHANGED,
                                 AdjustmentEvent.TRACK, value);
""", """      int old = getValue();
      model.setValue(value);
      if (getValue() != old)
        fireAdjustmentValueChanged(AdjustmentEvent.ADJUSTMENT_VALUE_CHANGED,
                                   AdjustmentEvent.TRACK, getValue());
"""),
] + [('AdjustmentEvent.TRACK, %s);' % n, 'AdjustmentEvent.TRACK, getValue());')
     for n in ('extent', 'minimum', 'maximum', 'newValue')])

# A new title or picture of a tab needs a new layout. Without it the tabs kept
# the width of the old one and were cut off.
patch('javax/swing/JTabbedPane.java', [
    ("""    ((Page) tabs.elementAt(index)).setTitle(title);
""", """    Page page = (Page) tabs.elementAt(index);
    String old = page.getTitle();
    page.setTitle(title);
    if (title == null ? old != null : ! title.equals(old))
      {
        revalidate();
        repaint();
      }
"""),
    ("""    ((Page) tabs.elementAt(index)).setIcon(icon);
""", """    Page page = (Page) tabs.elementAt(index);
    Icon old = page.getIcon();
    page.setIcon(icon);
    if (icon != old)
      {
        revalidate();
        repaint();
      }
"""),
] + [('    ((Page) tabs.elementAt(index)).set%s;\n' % c, '    ((Page) tabs.elementAt(index)).set%s;\n    repaint();\n' % c)
     for c in ('Enabled(enabled)', 'Background(background)', 'Foreground(foreground)')])

# Tabs in several rows: the last tab of a row may move to the next one, but
# never the only one. 0.92 took it from the wrong row, all tabs came into one
# row, and they were cut off.
P = 'javax/swing/plaf/basic/BasicTabbedPaneUI.java'
s = read(P)
a = s.index('    protected void normalizeTabRuns(')
b = s.index('\n    }\n', a) + 7
s = s[:a] + """    protected void normalizeTabRuns(int tabPlacement, int tabCount, int start,
                                    int max)
    {
      boolean rows = tabPlacement == SwingUtilities.TOP
        || tabPlacement == SwingUtilities.BOTTOM;
      for (int run = runCount - 1; run > 0; run--)
        {
          int last = lastTabInRun(tabCount, run);
          int size = 0;
          for (int i = tabRuns[run]; i <= last; i++)
            size += rows ? rects[i].width : rects[i].height;
          int before = 0;
          for (int i = tabRuns[run - 1]; i < tabRuns[run]; i++)
            before += rows ? rects[i].width : rects[i].height;
          while (tabRuns[run] - 1 > tabRuns[run - 1])
            {
              Rectangle r = rects[tabRuns[run] - 1];
              int tab = rows ? r.width : r.height;
              if (start + size + tab > max || size + tab > before)
                break;
              tabRuns[run]--;
              size += tab;
              before -= tab;
            }
          int pos = start;
          for (int i = tabRuns[run]; i <= last; i++)
            if (rows)
              {
                rects[i].x = pos;
                pos += rects[i].width;
              }
            else
              {
                rects[i].y = pos;
                pos += rects[i].height;
              }
        }
    }
""" + s[b:]
write(P, s)

# A component that wants the Tab key itself (jEdit) keeps the focus
patch('java/awt/DefaultKeyboardFocusManager.java', [
    ("""    AWTKeyStroke eventKeystroke = AWTKeyStroke.getAWTKeyStrokeForEvent (e);
""", """    if (! comp.getFocusTraversalKeysEnabled ())
      return;
    AWTKeyStroke eventKeystroke = AWTKeyStroke.getAWTKeyStrokeForEvent (e);
"""),
])

# A relative position counts from the component added last in this row or
# column, not from the one furthest away (fields of a person in GanttProject)
patch('java/awt/GridBagLayout.java', [
    ("""                      if (constraints.gridx > lastConstraints.gridx)
""", """                      if (constraints.gridx != lastConstraints.gridx)
"""),
    ("""                      if (constraints.gridy > lastConstraints.gridy)
""", """                      if (constraints.gridy != lastConstraints.gridy)
"""),
])

# The layout shows the component of the selected tab. With SCROLL_TAB_LAYOUT
# 0.92 made no new layout, so always the first component stayed (GanttProject).
patch(P, [
    ("""      if (tabPane.getTabLayoutPolicy() == JTabbedPane.WRAP_TAB_LAYOUT)
        tabPane.revalidate();
""", """      tabPane.revalidate();
"""),
])

# Tool tips: one at a time, never below the pointer, and gone when the pointer
# leaves the component. A tip that covered its button stayed for ever.
patch('javax/swing/ToolTipManager.java', [
    ("""    currentPoint = event.getPoint();

    currentComponent = (Component) event.getSource();
""", """    hideTip();
    currentPoint = event.getPoint();

    currentComponent = (Component) event.getSource();
"""),
    ("""    if (getContentPaneDeepestComponent(event) == currentComponent)
      return;

    currentPoint = event.getPoint();
    currentComponent = null;
""", """    if (event.getSource() != currentComponent)
      return;

    currentPoint = event.getPoint();
    currentComponent = null;
"""),
    ("""  void showTip()
  {
""", """  void showTip()
  {
    hideTip();
"""),
    ("""    p.translate(cP.x, cP.y);
    adjustLocation(p, pane, dims);
""", """    Point o = pane.getLocationOnScreen();
    p = new Point(p.x + cP.x - o.x, p.y + cP.y - o.y);
    adjustLocation(p, pane, dims);
    p.translate(o.x, o.y);
"""),
    ("""    if (p.y + d.height < c.getHeight())
      p.y += d.height;
    if (p.y + d.height > c.getHeight())
      p.y -= d.height;
""", """    if (p.y + 2 * d.height <= c.getHeight())
      p.y += d.height;
    else
      p.y -= d.height;
"""),
    ("    popup.show();\n", "    popup.show();\n    insideTimer.restart();\n"),
    ("""    if (popup != null)
      popup.hide();
""", """    Popup old = popup;
    popup = null;
    if (old != null)
      old.hide();
"""),
])

# A new text of the same size changes no layout
s = read('javax/swing/text/PlainView.java')
s, n = re.subn(r'( +)preferenceChanged\(null, maxLineLength != oldMaxLength, (linesAdded|true|false)\);',
               lambda m: m.group(0) if m.group(2) == 'true' else
               '%sif (maxLineLength != oldMaxLength%s)\n%s  preferenceChanged(null, maxLineLength != oldMaxLength, %s);'
               % (m.group(1), ' || linesAdded' if m.group(2) == 'linesAdded' else '', m.group(1), m.group(2)), s)
assert n == 3
write('javax/swing/text/PlainView.java', s)

# They got to know when an icon was loaded or its next frame came, but were
# not drawn again
patch('javax/swing/JLabel.java', [
    ("""    Icon currIcon = isEnabled() ? icon : disabledIcon;

    // XXX: Is this the correct way to check for image equality?
    if (currIcon != null && currIcon instanceof ImageIcon)
      return (((ImageIcon) currIcon).getImage() == img);

    return false;
""", """    Icon i = isEnabled() || disabledIcon == null ? icon : disabledIcon;
    return i instanceof ImageIcon && ((ImageIcon) i).getImage() == img
           && super.imageUpdate(img, infoflags, x, y, w, h);
"""),
])
patch('javax/swing/AbstractButton.java', [
    ("""    return current_icon == img;
""", """    Icon[] all = { default_icon, pressed_icon, disabledIcon, selectedIcon,
                   disabledSelectedIcon, rolloverIcon, rolloverSelectedIcon };
    for (int i = 0; i < all.length; i++)
      if (all[i] instanceof ImageIcon && ((ImageIcon) all[i]).getImage() == img)
        return super.imageUpdate(img, infoflags, x, y, w, h);
    return false;
"""),
])
patch('javax/swing/JLabel.java', [
    ("      setDisplayedMnemonicIndex(text.toUpperCase().indexOf(displayedMnemonic));\n",
     """      setDisplayedMnemonicIndex(displayedMnemonic == 0 ? -1
        : text.toUpperCase().indexOf(displayedMnemonic));
"""),
])

# Asked for each time something is painted
s = read('javax/swing/JLayeredPane.java')
a = s.index('    int numChildren = getComponentCount();\n', s.index('  public boolean isOptimizedDrawingEnabled()'))
b = s.index('    return result;\n', a) + len('    return result;\n')
s = s[:a] + """    for (int i = getComponentCount() - 1; i > 0; i--)
      {
        Component a = getComponent(i);
        if (! a.isVisible())
          continue;
        int x = a.getX(), y = a.getY(), w = a.getWidth(), h = a.getHeight();
        if (w <= 0 || h <= 0)
          continue;
        for (int j = i - 1; j >= 0; j--)
          {
            Component c = getComponent(j);
            if (c.isVisible() && c.getWidth() > 0 && c.getHeight() > 0
                && c.getX() < x + w && x < c.getX() + c.getWidth()
                && c.getY() < y + h && y < c.getY() + c.getHeight())
              return false;
          }
      }
    return true;
""" + s[b:]
write('javax/swing/JLayeredPane.java', s)

# The first menu opened only after seconds, see de.jamiga.swing.MenuPreparation
s = read('javax/swing/JMenuBar.java')
a = s.index('  protected void paintBorder(Graphics g)\n  {\n') + len('  protected void paintBorder(Graphics g)\n  {\n')
write('javax/swing/JMenuBar.java', s[:a] + '    de.jamiga.swing.MenuPreparation.start(this);\n' + s[a:])

# The names of the usual keys without a search, and only once for each item
patch('java/awt/event/KeyEvent.java', [
    ("""  public static String getKeyText(int keyCode)
  {
""", """  public static String getKeyText(int keyCode)
  {
    if (keyCode >= VK_A && keyCode <= VK_Z || keyCode >= VK_0 && keyCode <= VK_9)
      return String.valueOf((char) keyCode);
    return otherKeyText(keyCode);
  }

  private static String otherKeyText(int keyCode)
  {
"""),
])
patch('javax/swing/plaf/basic/BasicMenuItemUI.java', [
    ("""    KeyStroke accel = m.getAccelerator();
    String accelText = "";
""", """    KeyStroke accel = m.getAccelerator();
    if (accel != null && accel == lastAccelerator)
      return lastAcceleratorText;
    String accelText = "";
"""),
    ("""          accelText += accel.getKeyChar();
      }
""", """          accelText += accel.getKeyChar();
        lastAccelerator = accel;
        lastAcceleratorText = accelText;
      }
"""),
])
end_of('javax/swing/plaf/basic/BasicMenuItemUI.java', """
  /** What getAcceleratorString() returned the last time, and for what */
  private KeyStroke lastAccelerator;
  private String lastAcceleratorText;
""")

# (the popup has the size of the menu already: no need to ask for it again)
patch('javax/swing/Popup.java', [
    ("          panel.setLayout(new FlowLayout(0, 0, 0));\n", "          panel.setLayout(new java.awt.BorderLayout());\n"),
    ("import java.awt.FlowLayout;\n", ""),
    # the menu that opens last is above the others
    ("      layeredPane.add(panel, JLayeredPane.POPUP_LAYER);\n", "      layeredPane.add(panel, JLayeredPane.POPUP_LAYER, 0);\n"),
])

# A menu within a menu is as wide as the other items (it stood in the middle,
# and its own menu opened too far to the left)
patch('javax/swing/plaf/basic/BasicMenuUI.java', [
    ("    return c.getPreferredSize();\n", """    if (! ((JMenu) c).isTopLevelMenu())
      return null;
    return c.getPreferredSize();
"""),
])
# Programs draw key names at the size of the font, which can be more than the
# height of the font that the system has
patch('javax/swing/plaf/basic/BasicMenuItemUI.java', [
    ("""    // Respect the insets of the menu item.
    Insets i = m.getInsets();
""", """    if (pref.height > 0)
      pref.height = Math.max(pref.height, m.getFont().getSize());

    // Respect the insets of the menu item.
    Insets i = m.getInsets();
"""),
])

# ----- less work until a window opens (round 44) -----

# A text field made two documents: its look asked for one before the
# constructor made its own
for name in ('JTextField', 'JTextArea'):
    patch('javax/swing/%s.java' % name, [
        ("    setDocument(doc == null ? createDefaultModel() : doc);\n",
         "    if (doc != null)\n      setDocument(doc);\n"),
    ])
    end_of('javax/swing/%s.java' % name, """
  public void updateUI()
  {
    // (called by the constructor of JTextComponent)
    if (getDocument() == null)
      setDocument(createDefaultModel());
    super.updateUI();
  }
""")

# The editors and renderers of a table for numbers, dates and pictures only
# when there is a column with them. They are looked for by the name of the
# class, so that the classes are not loaded either.
s = read('javax/swing/JTable.java')


def body(s, head, code):
    """Replaces the body of a method"""
    assert s.count(head) == 1, head
    a = s.index(head) + len(head)
    return s[:a] + code + s[s.index('\n  }\n', a) + 1:]


s = body(s, '  protected void createDefaultEditors()\n  {\n', """    if (booleanInvertingEditor != null)
      {
        // another look and feel
        defaultEditorsByColumnClass.remove(Boolean.class);
        booleanInvertingEditor = null;
      }
""")
s = body(s, '  protected void createDefaultRenderers()\n  {\n', """    if (defaultRenderersByColumnClass.isEmpty())
      return;
    // another look and feel
    Object[] classes = defaultRenderersByColumnClass.keySet().toArray();
    for (int i = 0; i < classes.length; i++)
      if (rendererFor((Class) classes[i]) != null)
        defaultRenderersByColumnClass.remove(classes[i]);
""")
s = body(s, '  public TableCellEditor getDefaultEditor(Class columnClass)\n  {\n', """    TableCellEditor r = (TableCellEditor) defaultEditorsByColumnClass.get(columnClass);
    if (r == null)
      {
        if (columnClass == Boolean.class)
          {
            JCheckBox box = new BooleanCellRenderer().getCheckBox();
            box.setBorder(BorderFactory.createLineBorder(getGridColor(), 2));
            box.setBorderPainted(true);
            r = booleanInvertingEditor = new DefaultCellEditor(box);
          }
        else
          r = new DefaultCellEditor(new TableTextField());
        defaultEditorsByColumnClass.put(columnClass, r);
      }
    return r;
""")
s = body(s, '  public TableCellRenderer getDefaultRenderer(Class columnClass)\n  {\n', """    TableCellRenderer r = (TableCellRenderer) defaultRenderersByColumnClass.get(columnClass);
    if (r == null)
      {
        r = rendererFor(columnClass);
        if (r == null)
          r = new DefaultTableCellRenderer();
        defaultRenderersByColumnClass.put(columnClass, r);
      }
    return r;
""")
i = s.rindex('}')
s = s[:i] + """
  /** The special renderer for a class, or null */
  private TableCellRenderer rendererFor(Class columnClass)
  {
    String name = columnClass.getName();
    if (! name.startsWith("java"))
      return null;
    if (name.equals("java.lang.Boolean"))
      return new BooleanCellRenderer();
    if (name.equals("java.lang.Number"))
      return new NumberCellRenderer();
    if (name.equals("java.lang.Double"))
      return new FloatCellRenderer();
    if (name.equals("java.util.Date"))
      return new DateCellRenderer();
    if (name.equals("javax.swing.Icon") || name.equals("javax.swing.ImageIcon"))
      return new IconCellRenderer();
    return null;
  }
""" + s[i:]
write('javax/swing/JTable.java', s)

# Each value of the look and feel was looked for up to eight times
patch('javax/swing/UIDefaults.java', [
    ("""    Object obj = null;

    if (super.containsKey(key))
      {
        obj = super.get(key);
      }
    else if (key instanceof String)
""", """    Object obj = super.get(key);

    if (obj == null && bundles.size() > 0 && key instanceof String)
"""),
])
patch('javax/swing/UIManager.java', [
    ("""    public Object get(Object key)
    {
      Object val = super.get(key);
      if (val == null)
        val = fallback.get(key);
      return val;
    }

""", ""),    # (that of UIDefaults calls the other one)
])

# A component that is in no window yet: no event for the event thread, which
# would find nothing to do
patch('javax/swing/JComponent.java', [
    ("""    if (getParent() == null)
      return;

    if (! EventQueue.isDispatchThread())
""", """    if (getParent() == null)
      return;

    if (! isDisplayable())
      invalidate();
    else if (! EventQueue.isDispatchThread())
"""),
])

# While a window is laid out, each layout manager asks for the sizes of all
# components inside again. During one validate() or pack() a container
# remembers its sizes until something inside becomes invalid.
patch('java/awt/Container.java', [
    ("""        if (! isValid() && peer != null)
          {
            validateTree();
          }
""", """        if (! isValid() && peer != null)
          {
            int outer = beginLayout();
            try
              {
                validateTree();
              }
            finally
              {
                layoutPass = outer;
              }
          }
"""),
    ("""    if (layoutMgr != null)
      return layoutMgr.preferredLayoutSize (this);
""", """    if (layoutMgr != null)
      {
        int pass = layoutPass;
        Dimension d = prefSize;
        if (pass != 0 && prefPass == pass && d != null)
          return new Dimension(d);
        d = layoutMgr.preferredLayoutSize(this);
        if (pass != 0 && d != null)
          {
            prefSize = new Dimension(d);
            prefPass = pass;
          }
        return d;
      }
"""),
    ("""    if (layoutMgr != null)
      return layoutMgr.minimumLayoutSize (this);
""", """    if (layoutMgr != null)
      {
        int pass = layoutPass;
        Dimension d = minSize;
        if (pass != 0 && minPass == pass && d != null)
          return new Dimension(d);
        d = layoutMgr.minimumLayoutSize(this);
        if (pass != 0 && d != null)
          {
            minSize = new Dimension(d);
            minPass = pass;
          }
        return d;
      }
"""),
])
end_of('java/awt/Container.java', """
  /** The number of the validate() or pack() that is running, or 0 */
  static int layoutPass;
  private static int lastPass;

  /** The passes that prefSize and minSize were calculated in */
  int prefPass, minPass;

  /** Starts a pass, unless one is running; returns the value to restore */
  static int beginLayout()
  {
    int outer = layoutPass;
    if (outer == 0)
      layoutPass = ++lastPass;
    return outer;
  }
""")
patch('java/awt/Component.java', [
    ("""    if (parent != null && parent.valid)
      parent.invalidate();
""", """    if (parent != null)
      {
        if (Container.layoutPass != 0)
          for (Container p = parent; p != null; p = p.parent)
            p.prefPass = p.minPass = 0;
        if (parent.valid)
          parent.invalidate();
      }
"""),
])
patch('java/awt/Window.java', [
    ("""    setSize(getPreferredSize());

    validate();
""", """    Dimension size;
    int outer = beginLayout();
    try
      {
        size = getPreferredSize();
      }
    finally
      {
        layoutPass = outer;
      }
    setSize(size);

    validate();
"""),
])

# Classes that a program needs only later, or never
s = read('javax/swing/UIDefaults.java')
s = s.replace('    bundles = new LinkedList();\n', '')
s = s.replace('obj == null && bundles.size() > 0 &&', 'obj == null && bundles != null &&')
s = s.replace('    bundles.addFirst(name);\n', '    if (bundles == null)\n      bundles = new LinkedList();\n    bundles.addFirst(name);\n')
s = s.replace('    bundles.remove(name);\n', '    if (bundles != null)\n      bundles.remove(name);\n')
assert s.count('bundles') == 9, s.count('bundles')
write('javax/swing/UIDefaults.java', s)

# (made when it is needed, see dnd.py)
patch('javax/swing/JComponent.java', [('    setDropTarget(new DropTarget());\n', '')])

# The name of a style is not that of the element that has the style
patch('javax/swing/text/AbstractDocument.java', [
    ('      return (String) getAttribute(NameAttribute);\n', '      return isDefined(ElementNameAttribute) ? (String) getAttribute(ElementNameAttribute) : null;\n'),
])
for kind in ('Component', 'Icon'):
    patch('javax/swing/JTextPane.java', [
        ('    atts.addAttribute(StyleConstants.NameAttribute,\n                      StyleConstants.%sElementName);\n' % kind,
         '    atts.addAttribute(AbstractDocument.ElementNameAttribute,\n                      StyleConstants.%sElementName);\n' % kind),
    ])
    patch('javax/swing/text/StyleConstants.java', [
        ('    a.addAttribute(%sAttribute, c);\n' % kind,
         '    a.addAttribute(AbstractDocument.ElementNameAttribute, %sElementName);\n    a.addAttribute(%sAttribute, c);\n' % (kind, kind)),
    ])
patch('javax/swing/text/StyledEditorKit.java', [
    ('        throw new AssertionError("Unknown Element type: "\n                                 + element.getClass().getName() + " : "\n                                 + name);\n', '        view = new LabelView(element);\n'),
])

# A path can only be seen if all above it are expanded, and a program that
# scrolls to a path wants to see it (GanttProject: no tasks in the tree)
patch('javax/swing/JTree.java', [
    ('    if (path == null || isExpanded(path))\n      return;\n\n    try\n', '    if (path == null || isExpanded(path) || treeModel == null\n        || treeModel.isLeaf(path.getLastPathComponent()))\n      return;\n    expandPath(path.getParentPath());\n\n    try\n'),
    ('        fireTreeWillExpand(path);\n      }\n    catch (ExpandVetoException ev)\n      {\n        // We do nothing if attempt has been vetoed.\n', '        fireTreeWillExpand(path);\n      }\n    catch (ExpandVetoException ev)\n      {\n        return;\n'),
    ('      doExpandParents(parent, false);\n', '      doExpandParents(parent, true);\n'),
    ('    Rectangle rect = getPathBounds(path);\n    scrollRectToVisible(rect);\n', '    makeVisible(path);\n    Rectangle rect = getPathBounds(path);\n    if (rect != null)\n      scrollRectToVisible(rect);\n'),
])

# A menu item lost the key set with setAccelerator() as soon as its Action was
# switched on or off
patch('javax/swing/JMenuItem.java', [
    ('	  configurePropertiesFromAction(act);\n', '''	  String name = e.getPropertyName();
	  if (Action.ACCELERATOR_KEY.equals(name))
	    setAccelerator((KeyStroke) act.getValue(Action.ACCELERATOR_KEY));
	  else
	    JMenuItem.super.configurePropertiesFromAction(act);
'''),
])

# The same for the tool tips of the Metal look
patch('javax/swing/plaf/metal/MetalToolTipUI.java', [
    ('            int prefH = fm.getHeight() + insets.top + insets.bottom;\n            int prefW = fm.stringWidth(tipText) + insets.left + insets.right;\n',
     '            boolean html = de.jamiga.swing.HtmlText.is(tipText);\n            int prefH = (html ? de.jamiga.swing.HtmlText.get(tipText).getHeight(fm) : fm.getHeight()) + insets.top + insets.bottom;\n            int prefW = (html ? de.jamiga.swing.HtmlText.get(tipText).getWidth(fm) : fm.stringWidth(tipText)) + insets.left + insets.right;\n'),
    ('    g.drawString(text, vr.x, vr.y + ascent); \n', '    if (de.jamiga.swing.HtmlText.is(text))\n      de.jamiga.swing.HtmlText.get(text).paint(g, fm, vr.x, vr.y);\n    else\n      g.drawString(text, vr.x, vr.y + ascent); \n'),
])

# A tree whose look was set again (updateComponentTreeUI()) stayed empty, because
# the new layout did not know the model. And setRowHeight() had no effect.
patch('javax/swing/plaf/basic/BasicTreeUI.java', [
    ('    configureLayoutCache();\n    treeState.setRootVisible(tree.isRootVisible()); \n', '    configureLayoutCache();\n    if (treeModel != null)\n      {\n        treeState.setModel(treeModel);\n        updateLayoutCacheExpandedNodes();\n      }\n    treeState.setRootVisible(tree.isRootVisible()); \n'),
    ('          size.height = getMaxHeight(tree);\n          size.y =', '          size.height = tree.getRowHeight();\n          if (size.height <= 0)\n            size.height = getMaxHeight(tree);\n          size.y ='),
    ('      else if (property.equals(JTree.TREE_MODEL_PROPERTY))\n', '      else if (property.equals(JTree.ROW_HEIGHT_PROPERTY))\n        {\n          setRowHeight(tree.getRowHeight());\n          updateSize();\n        }\n      else if (property.equals(JTree.TREE_MODEL_PROPERTY))\n'),
])

# The editor that a program gave the tree was never asked (GanttProject: after a
# task was renamed, its node held a text instead of the task). As in the JDK, the
# tree's own editor comes first, a click elsewhere ends the editing before the
# selection changes, and the value goes to the node that was edited.
patch('javax/swing/plaf/basic/BasicTreeUI.java', [
    ("""    cellEditor = editor;
    createdCellEditor = true;
  }
""", """    updateCellEditor();
  }
"""),
    ("""    if (tree.isEditable() && cellEditor == null)
      setCellEditor(createDefaultCellEditor());
    createdCellEditor = true;
  }
""", """    TreeCellEditor editor = null;
    if (tree != null && tree.isEditable())
      {
        editor = tree.getCellEditor();
        if (editor == null)
          {
            editor = createDefaultCellEditor();
            ownEditor = editor;
            tree.setCellEditor(editor);
          }
      }
    createdCellEditor = editor != null && editor == ownEditor;
    if (editor != cellEditor)
      {
        if (cellEditor != null)
          cellEditor.removeCellEditorListener(cellEditorListener);
        cellEditor = editor;
        if (editor != null)
          editor.addCellEditorListener(cellEditorListener);
      }
  }

  /** The editor that was made here, not by the program */
  private TreeCellEditor ownEditor;
"""),
    ("""      else if (property.equals(JTree.CELL_RENDERER_PROPERTY))
""", """      else if (property.equals(JTree.CELL_EDITOR_PROPERTY)
               || property.equals(JTree.EDITABLE_PROPERTY))
        {
          if (isEditing(tree))
            cancelEditing(tree);
          updateCellEditor();
        }
      else if (property.equals(JTree.CELL_RENDERER_PROPERTY))
"""),
    ("""    TreeCellEditor tce = tree.getCellEditor();
    if (tce != null)
      tce.removeCellEditorListener(cellEditorListener);
""", """    if (cellEditor != null)
      cellEditor.removeCellEditorListener(cellEditorListener);
    cellEditor = null;
    if (ownEditor != null && tree.getCellEditor() == ownEditor)
      tree.setCellEditor(null);
    ownEditor = null;
    createdCellEditor = false;
"""),
    ("""    completeEditing(false, false, false);
    finish();
""", """    if (! isEditing(tree))
      return;
    completeEditing(false, false, false);
    finish();
"""),
    ("treeModel.valueForPathChanged(tree.getLeadSelectionPath(), value);",
     "treeModel.valueForPathChanged(editingPath, value);"),
    ("        && ed.isCellEditable(event))\n", "        && ed.isCellEditable(event == EDIT ? null : event))\n"),
    ("""        Component container = editingComponent.getParent();
        container.setBounds""", """        Component container = editingComponent.getParent();
        if (container == null)
          container = editingComponent;
        container.setBounds"""),
    ("""                  if (currentLead != null && currentLead.equals(path)
                      && e.getClickCount() == 1 && tree.isEditable())
""", """                  if (cellEditor != null && tree.isEditable()
                      && ! (cellEditor instanceof DefaultTreeCellEditor)
                      && cellEditor.isCellEditable(e))
                    {
                      selectPathForEvent(path, e);
                      startEditing(path, e);
                      return;
                    }
                  if (currentLead != null && currentLead.equals(path)
                      && e.getClickCount() == 1 && tree.isEditable()
                      && cellEditor instanceof DefaultTreeCellEditor)
"""),
])
patch('javax/swing/tree/DefaultTreeCellEditor.java', [
    ("""    lastRow = tree.getRowForPath(lastPath);
    stopCellEditing();
""", """    lastRow = tree.getRowForPath(lastPath);
    if (tree.getInvokesStopCellEditing())
      stopCellEditing();
    else
      cancelCellEditing();
"""),
])
# The event for a changed node named its value instead of the node
patch('javax/swing/tree/DefaultTreeModel.java', [
    ("""            node = newValue;
            path = path.getParentPath().pathByAddingChild(node);
""", ""),
])
patch('javax/swing/DefaultCellEditor.java', [
    ("""                                              int row)
  {
    delegate.setValue(value);
""", """                                              int row)
  {
    delegate.setValue(tree.convertValueToText(value, isSelected, expanded,
                                              leaf, row, false));
"""),
])

# The first row that is measured can find out the height of all rows. Then
# the table of the rows is made again, while it is being read here.
patch('javax/swing/tree/VariableHeightLayoutCache.java', [
    ('    Enumeration en = nodes.elements();\n', '    Enumeration en = new Vector(nodes.values()).elements();\n', 3),
])

# clearSelection() ended with a NullPointerException, and so did each change
# if the node was not visible
patch('javax/swing/JTree.java', [
    ('        if (path.equals(oldValue))\n          return;\n       \n        // Repaint', '        if (path == null ? oldValue == null : path.equals(oldValue))\n          return;\n       \n        // Repaint'),
    ('            repaint(getPathBounds(path));\n            selectionModel.addSelectionPath(path);\n', '            repaintPath(path);\n            selectionModel.addSelectionPath(path);\n'),
    ('        if (oldValue != null)\n          repaint(getPathBounds(oldValue));\n        \n        firePropertyChange(LEAD', '        if (oldValue != null)\n          repaintPath(oldValue);\n        \n        firePropertyChange(LEAD'),
    ('          repaint(getPathBounds(changed[i]));\n', '          repaintPath(changed[i]);\n'),
])
# null takes the selection away (GanttProject, a click beside the tasks)
patch('javax/swing/tree/DefaultTreeSelectionModel.java', [
    ('  public void setSelectionPath(TreePath path)\n  {\n', '  public void setSelectionPath(TreePath path)\n  {\n    if (path == null)\n      {\n        clearSelection();\n        return;\n      }\n'),
    ('  public void addSelectionPath(TreePath path)\n  {\n    if (! isPathSelected(path))', '  public void addSelectionPath(TreePath path)\n  {\n    if (path != null && ! isPathSelected(path))'),
])
# The selection of the rows, for a table with a tree in one column (TreeTable,
# the options of NetBeans): listSelectionModel was never made. The rows change
# as well when a node opens or closes.
M = 'javax/swing/tree/DefaultTreeSelectionModel.java'
patch(M, [
    ('    setSelectionMode(DISCONTIGUOUS_TREE_SELECTION);\n',
     '    listSelectionModel = new DefaultListSelectionModel();\n    leadIndex = -1;\n    setSelectionMode(DISCONTIGUOUS_TREE_SELECTION);\n'),
    ('    cloned.selection = (TreePath[]) selection.clone();\n',
     '    if (selection != null)\n      cloned.selection = (TreePath[]) selection.clone();\n'
     '    cloned.listenerList = new EventListenerList();\n    cloned.changeSupport = null;\n'),
    ('    rowMapper = mapper;\n', '    rowMapper = mapper;\n    resetRowSelection();\n'),
    ('  int getRow(TreePath path)\n  {\n    RowMapper mapper = getRowMapper();\n',
     '  int getRow(TreePath path)\n  {\n    RowMapper mapper = getRowMapper();\n    if (mapper == null || path == null)\n      return -1;\n'),
    ('    fireValueChanged(event);\n  }\n  \n', '    resetRowSelection();\n    fireValueChanged(event);\n  }\n  \n'),
    ('        leadIndex = selection.length - 1;\n        fireValueChanged(',
     '        leadIndex = selection.length - 1;\n        resetRowSelection();\n        fireValueChanged('),
    ("""                                                        oldLead, leadPath));
              }
          }
        insureRowContinuity();
""", """                                                        oldLead, leadPath));
              }
          }
        resetRowSelection();
        insureRowContinuity();
""", 2),
    ('          leadPath = null;\n\n        fireValueChanged(', '          leadPath = null;\n\n        resetRowSelection();\n        fireValueChanged('),
    # looked at the wrong path when more than one was given
    ('                    if (selection[i].equals(v0))\n', '                    if (selection[x].equals(v0))\n'),
    ('        selection = null;\n        fireValueChanged(event);\n', '        selection = null;\n        leadIndex = -1;\n        resetRowSelection();\n        fireValueChanged(event);\n'),
    ('                  ns[i] = getPath(j);\n', '                  ns[j] = getPath(rows[j]);\n'),
    ('    if (rowMapper == null)\n      return null;\n', '    if (rowMapper == null || selection == null)\n      return null;\n'),
    ("""  public void resetRowSelection()
  {
    // Nothing to do here.
  }
""", """  public void resetRowSelection()
  {
    DefaultListSelectionModel rows = listSelectionModel;
    if (rows == null)
      return;
    leadRow = getRow(leadPath);
    boolean wasAdjusting = rows.getValueIsAdjusting();
    rows.setValueIsAdjusting(true);
    rows.clearSelection();
    if (selection != null && rowMapper != null)
      {
        for (int i = 0; i < selection.length; i++)
          {
            int row = selection[i].equals(leadPath) ? -1 : getRow(selection[i]);
            if (row >= 0)
              rows.addSelectionInterval(row, row);
          }
        // the lead of the rows is the last one
        if (leadRow >= 0 && isPathSelected(leadPath))
          rows.addSelectionInterval(leadRow, leadRow);
      }
    rows.setValueIsAdjusting(wasAdjusting);
  }
"""),
    ('    changeSupport.addPropertyChangeListener(listener);\n',
     '    if (changeSupport == null)\n      changeSupport = new SwingPropertyChangeSupport(this);\n    changeSupport.addPropertyChangeListener(listener);\n'),
    ('    changeSupport.removePropertyChangeListener(listener);\n',
     '    if (changeSupport != null)\n      changeSupport.removePropertyChangeListener(listener);\n'),
    ('    return changeSupport.getPropertyChangeListeners();\n',
     '    return changeSupport == null ? new PropertyChangeListener[0] : changeSupport.getPropertyChangeListeners();\n'),
])
patch('javax/swing/plaf/basic/BasicTreeUI.java', [
    ('      treeState.setExpandedState(event.getPath(), %s);\n' % b,
     '      treeState.setExpandedState(event.getPath(), %s);\n      if (treeSelectionModel != null)\n        treeSelectionModel.resetRowSelection();\n' % b)
    for b in ('true', 'false')])
# A renderer may leave its Graphics moved (the tree in a table does: from the
# second row on all was drawn in the wrong place). Labels, nearly all
# renderers, do not and need no Graphics of their own.
patch('javax/swing/CellRendererPane.java', [
    ('        c.paint(graphics);\n', """        if (c instanceof JLabel)
          c.paint(graphics);
        else
          {
            Graphics own = graphics.create();
            try
              {
                c.paint(own);
              }
            finally
              {
                own.dispose();
              }
          }
"""),
])
# A program's own cell editor gets the mouse press, decides whether it starts
# and then gets the mouse. The nodes of a tree in a table open that way.
# JTable took every click as the start of an editor. The plain editors go on
# as before.
patch('javax/swing/JTable.java', [
    ('  public boolean editCellAt(int row, int column)\n  {\n',
     '  public boolean editCellAt(int row, int column)\n  {\n    if (hasOwnEditor(row, column))\n      return editCellAt(row, column, null);\n\n'),
    ('  public boolean editCellAt (int row, int column, EventObject e)\n  {\n    return editCellAt(row, column);\n',
     """  public boolean editCellAt (int row, int column, EventObject e)
  {
    if (! hasOwnEditor(row, column))
      return editCellAt(row, column);

    if (isEditing())
      {
        if (cellEditor != null && ! cellEditor.stopCellEditing())
          return false;
        if (isEditing())
          removeEditor();
      }
    TableCellEditor editor = getCellEditor(row, column);
    if (! isCellEditable(row, column) || ! editor.isCellEditable(e))
      return false;
    Component c = prepareEditor(editor, row, column);
    if (c == null)
      return false;
    editingRow = row;
    editingColumn = column;
    setCellEditor(editor);
    editorComp = c;
    removeAll();
    c.setBounds(getCellRect(row, column, false));
    add(c);
    c.validate();
    c.repaint();
    // (a mouse press goes on to the editor, which takes the focus then)
    if (! (e instanceof java.awt.event.MouseEvent))
      c.requestFocusInWindow();
    return true;
  }

  /** Whether the program brought its own class of editor for a cell */
  private boolean hasOwnEditor(int row, int column)
  {
    if (row < 0 || column < 0 || row >= getRowCount()
        || column >= getColumnCount())
      return false;
    TableCellEditor editor = getCellEditor(row, column);
    return editor != null && editor.getClass() != DefaultCellEditor.class;
"""),
    ('        repaint(editorComp.getBounds());        \n        editorComp = null;\n',
     '        repaint(editorComp.getBounds());        \n        editorComp = null;\n        setCellEditor(null);\n'),
    ('        repaint(editorComp.getBounds());\n        editorComp = null;\n',
     '        repaint(editorComp.getBounds());\n        editorComp = null;\n        setCellEditor(null);\n'),
])
patch('javax/swing/plaf/basic/BasicTableUI.java', [
    ('  public class MouseInputHandler implements MouseInputListener\n  {\n    Point begin, curr;\n',
     """  public class MouseInputHandler implements MouseInputListener
  {
    Point begin, curr;

    /** The part of an editor that gets the mouse until the button is up */
    private java.awt.Component inEditor;

    /**
     * Offers a press to the program's own editor of the cell
     *
     * @return true if an editor started with it
     */
    private boolean pressEditor(MouseEvent e)
    {
      inEditor = null;
      int row = table.rowAtPoint(begin);
      int column = table.columnAtPoint(begin);
      if (row == -1 || column == -1 || ! table.isCellEditable(row, column)
          || table.getCellEditor(row, column).getClass() == DefaultCellEditor.class
          || ! table.editCellAt(row, column, e))
        return false;
      java.awt.Component c = table.getEditorComponent();
      if (c != null)
        {
          Point p = javax.swing.SwingUtilities.convertPoint(table, begin, c);
          inEditor = javax.swing.SwingUtilities.getDeepestComponentAt(c, p.x, p.y);
          toEditor(e);
        }
      return true;
    }

    private boolean toEditor(MouseEvent e)
    {
      if (inEditor == null)
        return false;
      inEditor.dispatchEvent(javax.swing.SwingUtilities.convertMouseEvent(table, e, inEditor));
      return true;
    }
"""),
    ("""          TableCellEditor editor = table.getCellEditor(row, col);
          if (editor instanceof DefaultCellEditor)
""", """          TableCellEditor editor = table.getCellEditor(row, col);
          if (editor.getClass() != DefaultCellEditor.class)
            return;     // got the press
          if (editor instanceof DefaultCellEditor)
"""),
    ("""      if (table.isEnabled())
        {
          curr = new Point(e.getX(), e.getY());
""", """      if (table.isEnabled() && ! toEditor(e) && begin != null)
        {
          curr = new Point(e.getX(), e.getY());
"""),
    ("""          curr = new Point(e.getX(), e.getY());
          //if control""", """          curr = new Point(e.getX(), e.getY());
          boolean started = pressEditor(e);
          if (started && table.isEditing()
              && ! table.getCellEditor().shouldSelectCell(e))
            return;
          //if control"""),
    ("""            if (table.isEditing())
              table.editingStopped(new ChangeEvent(e));

          // Must request focus explicitly.
          table.requestFocusInWindow();
""", """            if (table.isEditing() && ! started)
              table.editingStopped(new ChangeEvent(e));

          // Must request focus explicitly.
          if (! started)
            table.requestFocusInWindow();
"""),
    ("""          begin = null;
          curr = null;
""", """          toEditor(e);
          inEditor = null;
          begin = null;
          curr = null;
"""),
])
# (nothing selected before or after: no cell to tell about. This exception
# ended every click in a table whose accessible name was set. The selection
# was also taken away first, a tree in the table told its listeners so.)
patch('javax/swing/JTable.java', [
    ('    public Accessible getAccessibleAt(int r, int c)\n    {\n      TableCellRenderer cellRenderer',
     '    public Accessible getAccessibleAt(int r, int c)\n    {\n      if (r < 0 || c < 0 || r >= getRowCount() || c >= getColumnCount())\n        return null;\n      TableCellRenderer cellRenderer'),
    # the press that starts such an editor also selects its cell
    ('    if (isEditing())\n      editingStopped(null);\n', '    if (isEditing() && (cellEditor == null || cellEditor.getClass() == DefaultCellEditor.class))\n      editingStopped(null);\n'),
    ('         selectionModel.clearSelection();\n        selectionModel.setSelectionInterval', '        selectionModel.setSelectionInterval'),
    ('        getColumnModel().getSelectionModel().clearSelection();\n        getColumnModel().getSelectionModel().setSelectionInterval(', '        getColumnModel().getSelectionModel().setSelectionInterval('),
])
# All data are new (fireTableDataChanged(), the last row is then
# Integer.MAX_VALUE): the height of the part to draw became 0 and the table
# did not get its new size
patch('javax/swing/JTable.java', [
    ('  private void handleUpdate(TableModelEvent ev)\n  {\n', """  private void handleUpdate(TableModelEvent ev)
  {
    if (ev.getLastRow() == Integer.MAX_VALUE)
      {
        clearSelection();
        checkSelection();
        rowHeights = null;
        resizeAndRepaint();
        return;
      }
"""),
    ('        dirty.height = (lastRow + 1) * getRowHeight();\n', '        dirty.height = (lastRow - firstRow + 1) * getRowHeight();\n'),
])
# The lines down to nodes below the part that is drawn: only those of the last
# visible row and of the nodes it is in can cross it. All rows below were
# looked at, in a table with a tree again for each row.
patch('javax/swing/plaf/basic/BasicTreeUI.java', [
    ("""          for (int i = endIndex + 1; i < rows; i++)
            {
              TreePath path = treeState.getPathForRow(i);
              if (isLastChild(path))
                paintVerticalPartOfLeg(g, clip, insets, path);
            }
""", """          {
            TreePath open = treeState.getPathForRow(endIndex);
            if (open != null && ! tree.isExpanded(open))
              open = open.getParentPath();
            for (; open != null; open = open.getParentPath())
              {
                Object node = open.getLastPathComponent();
                int n = treeModel.getChildCount(node);
                if (n == 0)
                  continue;
                TreePath last = open.pathByAddingChild(treeModel.getChild(node, n - 1));
                if (treeState.getRowForPath(last) > endIndex)
                  paintVerticalPartOfLeg(g, clip, insets, last);
              }
          }
"""),
])
end_of('javax/swing/JTree.java', '''
  void repaintPath(TreePath path)
  {
    Rectangle r = getPathBounds(path);
    if (r != null)
      repaint(r);
  }
''')

# The listener that closes the menus, with the first menu
patch('javax/swing/plaf/basic/BasicLookAndFeel.java', [
    ("""    Toolkit toolkit = Toolkit.getDefaultToolkit();
    popupHelper = new PopupHelper();
    toolkit.addAWTEventListener(popupHelper, AWTEvent.MOUSE_EVENT_MASK);
  }
""", """    // (see watchMouse())
  }

  /** Called when a menu opens: a click next to it closes it */
  public void watchMouse()
  {
    if (popupHelper != null)
      return;
    popupHelper = new PopupHelper();
    Toolkit.getDefaultToolkit().addAWTEventListener(popupHelper, AWTEvent.MOUSE_EVENT_MASK);
  }
"""),
    ("    toolkit.removeAWTEventListener(popupHelper);\n",
     "    if (popupHelper != null)\n      toolkit.removeAWTEventListener(popupHelper);\n"),
])
patch('javax/swing/MenuSelectionManager.java', [
    ("""    int minSize = path.length; // size of the smaller path.
""", """    LookAndFeel look = UIManager.getLookAndFeel();
    if (look instanceof javax.swing.plaf.basic.BasicLookAndFeel)
      ((javax.swing.plaf.basic.BasicLookAndFeel) look).watchMouse();

    int minSize = path.length; // size of the smaller path.
"""),
])

for name in ('SwingUtilities', 'plaf/basic/BasicLabelUI', 'plaf/basic/BasicButtonUI', 'plaf/basic/BasicToolTipUI'):
    s = read('javax/swing/%s.java' % name)
    assert s.count('(de.jamiga.swing.HtmlText.is(text))') == 1, name
    write('javax/swing/%s.java' % name, s.replace(
        '(de.jamiga.swing.HtmlText.is(text))',
        '(text != null && text.startsWith("<") && de.jamiga.swing.HtmlText.is(text))'))

# AWTEventMulticaster implements all 15 listener interfaces: only for the
# second listener
for name in ('java/awt/Component', 'java/awt/Container', 'java/awt/Window', 'java/awt/Button',
             'java/awt/MenuItem', 'java/awt/TextComponent', 'java/awt/TextField', 'java/awt/List',
             'java/awt/Checkbox', 'java/awt/CheckboxMenuItem', 'java/awt/Choice', 'java/awt/Scrollbar',
             'java/awt/ScrollPaneAdjustable'):
    s = read(name + '.java')
    s, n = re.subn(r'(\w+)\s*=\s*AWTEventMulticaster\.add\s*\(\1,\s*(\w+)\);',
                   r'\1 = \1 == null ? \2 : AWTEventMulticaster.add(\1, \2);', s)
    assert n > 0 and s.count('AWTEventMulticaster.add') == n, name
    write(name + '.java', s)

# The default button: all key bindings of the window were registered again
# for each of its four keys
patch('javax/swing/LookAndFeel.java', [
    ("""    if (keys == null)
      return;
    for (int i = 0; i < keys.length - 1; i += 2)
""", """    if (keys == null)
      return;
    ComponentInputMap all = retMap instanceof ComponentInputMap
                            ? (ComponentInputMap) retMap : null;
    if (all != null)
      all.hold(true);
    for (int i = 0; i < keys.length - 1; i += 2)
"""),
    ("""        retMap.put(keyStroke, keys[i + 1]);
      }
""", """        retMap.put(keyStroke, keys[i + 1]);
      }
    if (all != null)
      all.hold(false);
"""),
])
s = read('javax/swing/ComponentInputMap.java')
s = s.replace('    if (component != null)\n', '    if (component != null && ! held)\n')
write('javax/swing/ComponentInputMap.java', s)
end_of('javax/swing/ComponentInputMap.java', """
  private boolean held;

  /** While it is held, the window does not learn of changes */
  void hold(boolean held)
  {
    this.held = held;
    if (! held && component != null)
      component.updateComponentInputMap(this);
  }
""")

# (HashMap is there anyway, LinkedHashMap is not)
s = read('java/awt/AWTKeyStroke.java')
a = s.index('  private static final LinkedHashMap cache = ')
b = s.index('  };\n', a) + len('  };\n')
s = s[:a] + '  private static final HashMap cache = new HashMap(61);\n' + s[b:]
s = s.replace('import java.util.LinkedHashMap;\n', '')
assert s.count('cache.put(') == 2 and 'import java.util.HashMap;' in s
s = s.replace('      cache.put(stroke, stroke);\n', """      {
        if (cache.size() > 2048)
          cache.clear();
        cache.put(stroke, stroke);
      }
""")
write('java/awt/AWTKeyStroke.java', s)

patch('javax/swing/KeyboardManager.java', [
    ("""    Hashtable keyToComponent = getHashtableForTopLevel(topLevel);

    for (Iterator i""", """    Hashtable keyToComponent = getHashtableForTopLevel(topLevel);
    if (keyToComponent.isEmpty())
      return;

    for (Iterator i"""),
])

# A look of a program (NetBeans) may bring its own title bar
patch('javax/swing/plaf/metal/MetalInternalFrameUI.java', [
    ("""    MetalInternalFrameTitlePane title = (MetalInternalFrameTitlePane) northPane;
    title.setPalette(isPalette);
""", """    if (northPane instanceof MetalInternalFrameTitlePane)
      ((MetalInternalFrameTitlePane) northPane).setPalette(isPalette);
"""),
])

# As in the JDK: no colour means the one that the Graphics has
patch('javax/swing/border/LineBorder.java', [
    ("    if ((color == null) || (thickness < 0))\n", "    if (thickness < 0)\n"),
    ("      g.setColor(lineColor);\n", "      if (lineColor != null)\n        g.setColor(lineColor);\n"),
    ("(lineColor.getAlpha() == 255)", "lineColor != null && (lineColor.getAlpha() == 255)"),
])

# The component had no size, so a label painted its text half outside; and
# adding it to the container itself makes that one lay out again
patch('javax/swing/SwingUtilities.java', [
    ("""    Container parent = c.getParent();
    if (parent != null)
      parent.remove(c);
    if (p != null)
      p.add(c);
    
    Shape savedClip = g.getClip();
    
    g.setClip(x, y, w, h);
    g.translate(x, y);

    c.paint(g);
    
    g.translate(-x, -y);
    g.setClip(savedClip);
""", """    Container shell = c.getParent();
    if (! (shell instanceof CellRendererPane))
      {
        shell = new CellRendererPane();
        shell.add(c);
      }
    if (p != null && shell.getParent() != p)
      p.add(shell);
    ((CellRendererPane) shell).paintComponent(g, c, p, x, y, w, h, false);
"""),
])

# Return in the file name means "Open", and the file name has the focus when
# the dialog opens, as in the JDK
patch('javax/swing/plaf/metal/MetalFileChooserUI.java', [
    ("    fileTextField = new JTextField();\n",
     """    fileTextField = new JTextField()
      {
        public void addNotify()
        {
          super.addNotify();
          final java.awt.Window window = SwingUtilities.getWindowAncestor(this);
          if (window != null)
            window.addWindowListener(new java.awt.event.WindowAdapter()
              {
                public void windowActivated(java.awt.event.WindowEvent event)
                {
                  window.removeWindowListener(this);
                  selectAll();
                  requestFocus();
                }
              });
        }
      };
    fileTextField.addActionListener(getApproveSelectionAction());
"""),
])

# File dialogs on AmigaOS: a volume ("Work:") is a root, its name is the path,
# and the box above the files offers all volumes, as in the JDK on Windows
patch('javax/swing/filechooser/FileSystemView.java', [
    ("""    File[] roots = File.listRoots();
    if (roots == null)
      return null;
    return roots[0];
""", "    return f;\n"),
    ("""    File[] roots = File.listRoots();
    if (roots == null || dir == null)
      return false;
    String filename = dir.getAbsolutePath();
    for (int i = 0; i < roots.length; i++)
      if (roots[i].getAbsolutePath().equals(filename))
	return true;
    return false;
""", "    return dir != null && dir.getPath().endsWith(\":\");\n"),
])
patch('javax/swing/plaf/metal/MetalFileChooserUI.java', [
    ("""      selectedIndex = items.indexOf(selectedDirectory);
""", """      // the volumes before and behind the one of this drawer
      File[] roots = fsv.getRoots();
      int depth = items.size();
      int first = 0;
      boolean found = false;
      for (int i = 0; roots != null && i < roots.length; i++)
        {
          if (depth > 0 && roots[i].getPath().equalsIgnoreCase(((File) items.get(first)).getPath()))
            found = true;
          else if (found)
            items.add(roots[i]);
          else
            items.add(first++, roots[i]);
        }
      selectedIndex = depth > 0 ? first + depth - 1 : -1;
"""),
    ("      return Math.max(index, 0);\n", """      int depth = 0;
      for (File f = index >= 0 && index < items.size() ? (File) items.get(index) : null;
           f != null && (f = f.getParentFile()) != null; )
        depth++;
      return depth;
"""),
])

# Return in a text field that does nothing with it is for the default button
patch('javax/swing/JTextField.java', [
    ("          textField.fireActionPerformed();\n", """          JRootPane root = textField.getRootPane();
          JButton button = root == null ? null : root.getDefaultButton();
          if (button == null || textField.getActionListeners().length > 0)
            textField.fireActionPerformed();
          else
            button.doClick();
"""),
])
# The listeners get the command of setActionCommand(): Return in the address of
# the example Browser opened the file dialog
patch('javax/swing/JTextField.java', [
    ("    ActionEvent event = new ActionEvent(this, 0, getText());\n",
     """    ActionEvent event = new ActionEvent(this, ActionEvent.ACTION_PERFORMED,
      actionCommand != null ? actionCommand : getText());
"""),
    ("    ActionEvent event = new ActionEvent(this, 0, command);\n",
     "    ActionEvent event = new ActionEvent(this, ActionEvent.ACTION_PERFORMED, command);\n"),
])
# null takes the property away
patch('javax/swing/text/AbstractDocument.java', [
    ("    properties.put(key, value);\n", """    if (value == null)
      properties.remove(key);
    else
      properties.put(key, value);
"""),
])

# A file chooser can be a part of a window of the program (the wizards of
# NetBeans): "Open", "Cancel" and a double click closed that window, and the
# program did not get the drawer. Only the dialog of showDialog() is closed.
patch('javax/swing/JFileChooser.java', [
    ("    JDialog dialog = new JDialog(toUse);\n", """    JDialog dialog = new JDialog(toUse);
    putClientProperty("JFileChooser.dialog", dialog);
"""),
])
patch('javax/swing/plaf/basic/BasicFileChooserUI.java', [
    ("""    Window owner = SwingUtilities.windowForComponent(filechooser);
    if (owner instanceof JDialog)
""", """    Object owner = filechooser.getClientProperty("JFileChooser.dialog");
    if (owner instanceof JDialog)
"""),
    # a drawer is a selection if the program asked for one
    ("""	  selectedDir = file;
	  filechooser.setSelectedFile(null);
""", """	  selectedDir = file;
	  filechooser.setSelectedFile(filechooser.isDirectorySelectionEnabled() ? file : null);
"""),
])
# setControlButtonsAreShown() is for "Open" and "Cancel", not for the row at
# the top; and who chooses a drawer sees its name after going there
patch('javax/swing/plaf/metal/MetalFileChooserUI.java', [
    ("      Window owner = SwingUtilities.windowForComponent(fc);\n",
     '      Object owner = fc.getClientProperty("JFileChooser.dialog");\n'),
    ("""          if (filechooser.getControlButtonsAreShown())
            {
              topPanel.add(controls, BorderLayout.EAST);
            }
          else
            topPanel.remove(controls);
          topPanel.revalidate();
          topPanel.repaint();
          topPanel.doLayout();
""", """          if (filechooser.getControlButtonsAreShown())
            bottomPanel.add(buttonPanel);
          else
            bottomPanel.remove(buttonPanel);
          bottomPanel.revalidate();
          bottomPanel.repaint();
"""),
    ("    bottomPanel.add(buttonPanel, BorderLayout.SOUTH);\n", """    this.buttonPanel = buttonPanel;
    if (fc.getControlButtonsAreShown())
      bottomPanel.add(buttonPanel);
"""),
    ("""          setDirectory(currentDirectory);
          boolean hasParent""", """          setDirectory(currentDirectory);
          if (filechooser.isDirectorySelectionEnabled()
              && ! filechooser.isFileSelectionEnabled())
            setFileName(currentDirectory.getPath());
          boolean hasParent"""),
])

# In an editor with several lines Tab is a character; Control and Tab goes on
# to the next component
end_of('javax/swing/text/JTextComponent.java', """
  public java.util.Set getFocusTraversalKeys(int id)
  {
    if (! isEditable() || areFocusTraversalKeysSet(id)
        || ! (this instanceof javax.swing.JTextArea || this instanceof javax.swing.JEditorPane)
        || (id != java.awt.KeyboardFocusManager.FORWARD_TRAVERSAL_KEYS
            && id != java.awt.KeyboardFocusManager.BACKWARD_TRAVERSAL_KEYS))
      return super.getFocusTraversalKeys(id);
    int modifiers = java.awt.event.InputEvent.CTRL_DOWN_MASK;
    if (id == java.awt.KeyboardFocusManager.BACKWARD_TRAVERSAL_KEYS)
      modifiers |= java.awt.event.InputEvent.SHIFT_DOWN_MASK;
    return java.util.Collections.singleton(java.awt.AWTKeyStroke.getAWTKeyStroke(
      java.awt.event.KeyEvent.VK_TAB, modifiers));
  }
""")

# An editor of a tree may have no renderer (NetBeans)
patch('javax/swing/tree/DefaultTreeCellEditor.java', [
    ("""  {
    renderer.getTreeCellRendererComponent(tree, value, isSelected, expanded, 
                                          leaf, row, true);
""", """  {
    if (renderer == null)
      {
        offset = 0;
        return;
      }
    renderer.getTreeCellRendererComponent(tree, value, isSelected, expanded, 
                                          leaf, row, true);
"""),
    ("""        if (isLeaf)
          renderer.setIcon(renderer.getLeafIcon());
""", """        if (renderer == null)
          ;
        else if (isLeaf)
          renderer.setIcon(renderer.getLeafIcon());
"""),
    ("        editingIcon = renderer.getIcon();\n", "        editingIcon = renderer == null ? null : renderer.getIcon();\n"),
    ("    else\n      this.font = renderer.getFont();\n", "    else if (renderer != null)\n      this.font = renderer.getFont();\n"),
    # (their node is only asked if it can be renamed when there is a path)
    ("""  { 
    if (editingComponent == null)
""", """  { 
    if (lastPath == null && event instanceof MouseEvent)
      return false;
    if (editingComponent == null)
"""),
])

# Esc in a file dialog is "Cancel" as in the JDK, wherever the focus is
patch('javax/swing/JFileChooser.java', [
    ("""    dialog.setModal(true);
    dialog.invalidate();
""", """    dialog.getRootPane().registerKeyboardAction(new ActionListener()
      {
        public void actionPerformed(ActionEvent e)
        {
          cancelSelection();
          Object own = getClientProperty("JFileChooser.dialog");
          if (own instanceof JDialog)
            ((JDialog) own).dispose();
        }
      }, KeyStroke.getKeyStroke(java.awt.event.KeyEvent.VK_ESCAPE, 0),
      JComponent.WHEN_IN_FOCUSED_WINDOW);
    dialog.setModal(true);
    dialog.invalidate();
"""),
])
