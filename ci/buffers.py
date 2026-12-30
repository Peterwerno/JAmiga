#!/usr/bin/env python3
"""BufferStrategy, windows as large as the screen, and Robot.

Usage: ci/buffers.py <Classpath 0.12> <classpath/>

Classpath 0.12 only has the names. Component gets the code that Canvas and
Window share; the buffer itself is de.jamiga.intuition.peer.IntuiVolatileImage.
See docs/BUILDING.md.
"""
import shutil, sys

CP, OWN = sys.argv[1:3]

def patch(name, reps):
    p = CP + '/' + name
    s = open(p, encoding='latin-1').read()
    for old, new in reps:
        assert s.count(old) == 1, (name, s.count(old), old)
        s = s.replace(old, new)
    open(p, 'w', encoding='latin-1').write(s)

shutil.copy(OWN + '/java/awt/Robot.java', CP + '/java/awt/')

patch('gnu/java/awt/ClasspathToolkit.java', [('''  public abstract GraphicsEnvironment getLocalGraphicsEnvironment();
''', '''  public abstract GraphicsEnvironment getLocalGraphicsEnvironment();

  /** What java.awt.Robot works with */
  public java.awt.peer.RobotPeer createRobot (java.awt.GraphicsDevice screen)
    throws java.awt.AWTException
  {
    throw new java.awt.AWTException ("no robot");
  }

  /** Waits until the input that came is in the event queue */
  public void waitForInput ()
  {
  }
''')])

# ----- BufferStrategy -----

p = CP + '/java/awt/Component.java'
s = open(p, encoding='latin-1').read()
a = s.index('  protected class BltBufferStrategy extends BufferStrategy\n')
b = s.index('  } // class BltBufferStrategy\n', a)
s = s[:a] + '''  protected class BltBufferStrategy extends BufferStrategy
  {
    protected BufferCapabilities caps;
    /** All the same one: more would only take chip memory */
    protected VolatileImage[] backBuffers;
    protected boolean validatedContents;
    protected int width;
    protected int height;

    protected BltBufferStrategy(int num, BufferCapabilities caps)
    {
      this.caps = caps;
      createBackBuffers(num - 1);
    }

    /** With 0 the program draws into the window itself */
    protected void createBackBuffers(int num)
    {
      width = Component.this.getWidth();
      height = Component.this.getHeight();
      if (num <= 0)
        {
          backBuffers = null;
          return;
        }
      VolatileImage buffer
        = de.jamiga.intuition.peer.IntuiVolatileImage.buffer(Component.this);
      backBuffers = new VolatileImage[num];
      for (int i = 0; i < num; i++)
        backBuffers[i] = buffer;
    }

    public BufferCapabilities getCapabilities()
    {
      return caps;
    }

    public Graphics getDrawGraphics()
    {
      revalidate();
      return backBuffers == null ? getGraphics() : backBuffers[0].getGraphics();
    }

    public void show()
    {
      if (backBuffers == null)
        return;
      Graphics g = getGraphics();
      if (g == null)
        return;
      try
        {
          de.jamiga.intuition.peer.IntuiVolatileImage.show(backBuffers[0], g);
        }
      finally
        {
          g.dispose();
        }
    }

    /** The component has another size: a new buffer, which is empty */
    protected void revalidate()
    {
      validatedContents = false;
      if (backBuffers == null)
        return;
      if (peer != null
          && ! de.jamiga.intuition.peer.IntuiVolatileImage.fits(backBuffers[0]))
        {
          backBuffers[0].flush();
          createBackBuffers(backBuffers.length);
          validatedContents = true;
        }
      else if (backBuffers[0].validate(getGraphicsConfiguration())
               != VolatileImage.IMAGE_OK)
        validatedContents = true;
    }

    public boolean contentsLost()
    {
      return backBuffers != null && backBuffers[0].contentsLost();
    }

    public boolean contentsRestored()
    {
      return validatedContents;
    }

    void free()
    {
      if (backBuffers != null)
        backBuffers[0].flush();
    }
''' + s[b:]
old = '  protected class BltBufferStrategy extends BufferStrategy\n'
# (this comment ends right in front of the class)
assert s.count('''   * @XXX Shell class, to allow compilation. This needs documentation and
   * correct implementation.
   */
''' + old) == 1
s = s.replace('''   * @XXX Shell class, to allow compilation. This needs documentation and
   * correct implementation.
   */
''' + old, '''   */
''' + old)
for old, new in [
('''    protected void createBuffers(int num, BufferCapabilities caps)
      throws AWTException {}
''', '''    protected void createBuffers(int num, BufferCapabilities caps)
      throws AWTException
    {
      if (num < 2)
        throw new IllegalArgumentException("Number of buffers cannot be less than two");
      if (peer == null)
        throw new IllegalStateException("Component must have a valid peer");
      if (caps == null || ! caps.isPageFlipping())
        throw new IllegalArgumentException("Page flipping capabilities must be specified");
      // (always ends in an AWTException)
      peer.createBuffers(num, caps);
    }
'''),
('''  protected class FlipBufferStrategy extends BufferStrategy
''', '''  /** For Canvas and Window */
  void makeBuffers(int num)
  {
    try
      {
        makeBuffers(num, new BufferCapabilities(new ImageCapabilities(true),
                                                new ImageCapabilities(true), null));
      }
    catch (AWTException e)
      {
        throw (Error) new InternalError().initCause(e);
      }
  }

  void makeBuffers(int num, BufferCapabilities caps)
    throws AWTException
  {
    if (num < 1)
      throw new IllegalArgumentException("Number of buffers must be at least 1");
    if (caps == null)
      throw new IllegalArgumentException("No capabilities specified");
    if (peer == null)
      throw new IllegalStateException("Component must have a valid peer");
    BufferStrategy old = bufferStrategy;
    if (caps.isPageFlipping())
      bufferStrategy = new FlipBufferStrategy(num, caps);
    else
      bufferStrategy = new BltBufferStrategy(num, caps);
    if (old instanceof BltBufferStrategy)
      ((BltBufferStrategy) old).free();
  }

  protected class FlipBufferStrategy extends BufferStrategy
'''),
# not from the configuration: that does not know the background
('''    if (GraphicsEnvironment.isHeadless())
      return null;
    GraphicsConfiguration config = getGraphicsConfiguration();
    return config == null ? null
      : config.createCompatibleVolatileImage(width, height);
''', '''    for (Component c = this; c != null; c = c.parent)
      if (c.peer != null && ! c.isLightweight())
        return c.peer.createVolatileImage(width, height);
    return null;
'''),
('''    if (GraphicsEnvironment.isHeadless())
      return null;
    GraphicsConfiguration config = getGraphicsConfiguration();
    return config == null ? null
      : config.createCompatibleVolatileImage(width, height, caps);
''', '''    return createVolatileImage(width, height);
''')]:
    assert s.count(old) == 1, old
    s = s.replace(old, new)
open(p, 'w', encoding='latin-1').write(s)

METHODS = '''
  /**
   * Makes buffers to draw into; show() copies them to the screen, so that
   * nothing flickers.
   *
   * @param numBuffers how many, with the one that is in sight
   * @since 1.4
   */
  public void createBufferStrategy(int numBuffers)
  {
    makeBuffers(numBuffers);
  }

  /**
   * @throws AWTException if there are no buffers with these capabilities
   * @since 1.4
   */
  public void createBufferStrategy(int numBuffers, BufferCapabilities caps)
    throws AWTException
  {
    makeBuffers(numBuffers, caps);
  }
'''
patch('java/awt/Canvas.java', [('''
  /**
   * The buffer strategy associated with this canvas.
   */
  transient BufferStrategy bufferStrategy;
''', METHODS)])
patch('java/awt/Window.java', [('''  /**
   * Sends this window to the back so that all other windows display in
''', METHODS[1:] + '''
  /**
   * @return the buffer strategy, or null
   * @since 1.4
   */
  public java.awt.image.BufferStrategy getBufferStrategy()
  {
    return bufferStrategy;
  }

  /**
   * Sends this window to the back so that all other windows display in
''')])

patch('java/awt/BufferCapabilities.java', [('''  public boolean isFullScreenRequired()
  {
    return true;
''', '''  public boolean isFullScreenRequired()
  {
    return false;
''')])
patch('java/awt/GraphicsConfiguration.java', [
('''    throw new AWTException("not implemented");
''', '''    return createCompatibleVolatileImage(w, h);
'''),
('''  public BufferCapabilities getBufferCapabilities()
  {
    throw new Error("not implemented");
''', '''  public BufferCapabilities getBufferCapabilities()
  {
    return new BufferCapabilities(getImageCapabilities(), getImageCapabilities(), null);
'''),
('''  public ImageCapabilities getImageCapabilities()
  {
    throw new Error("not implemented");
''', '''  public ImageCapabilities getImageCapabilities()
  {
    return new ImageCapabilities(false);
''')])

# ----- A window as large as the screen -----

patch('java/awt/GraphicsDevice.java', [
('''  private Window full_screen;
''', '''  private Window full_screen;

  /** Where that window was before */
  private Rectangle old_bounds;
'''),
('''    if (full_screen != null)
      ; // XXX Restore the previous window to normal mode.
    full_screen = w;
    // XXX If w != null, make it full-screen.
    throw new Error("not implemented");
''', '''    if (w == full_screen)
      return;
    if (full_screen != null)
      full_screen.setBounds(old_bounds);
    full_screen = w;
    if (w == null)
      return;
    old_bounds = w.getBounds();
    w.setBounds(getDefaultConfiguration().getBounds());
    w.show();
    w.toFront();
'''),
])
