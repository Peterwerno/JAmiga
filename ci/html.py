#!/usr/bin/env python3
"""HTML in JEditorPane: the classes for styled text and HTML of Classpath 0.98.

Those of 0.92 (ci/swing.py) were not finished: lists had no view, tables
threw errors, headings and links looked like the rest of the text. Those of
0.98 know style sheets, tables, lists, forms and frames. They are written for
Java 5 in a few places, which are changed back here.

Usage: ci/html.py <classpath-0.12 dir> <classpath-0.98 dir>
Called by ci/classpath.sh, after ci/swing.py.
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


def end_of(name, text):
    """Puts a text before the last brace of a file"""
    s = read(name)
    i = s.rindex('}')
    write(name, s[:i] + text + s[i:])


# ----- what comes from Classpath 0.98 -----

names = ['javax/swing/text/%s.java' % n for n in (
    'BoxView', 'CompositeView', 'ComponentView', 'FlowView', 'GlyphView',
    'LabelView', 'ParagraphView', 'ZoneView', 'View', 'DefaultStyledDocument',
    'ElementIterator', 'StyleContext', 'StyleConstants', 'SimpleAttributeSet',
    'StyledEditorKit', 'MutableAttributeSet', 'AttributeSet',
    'WrappedPlainView')]
names += ['javax/swing/JEditorPane.java', 'javax/swing/JTextPane.java']
for d in ('javax/swing/text/html', 'gnu/javax/swing/text/html'):
    shutil.rmtree(os.path.join(CP, d))
    shutil.copytree(os.path.join(NEW, d), os.path.join(CP, d))
    for top, _, files in os.walk(os.path.join(CP, d)):
        names += [os.path.relpath(os.path.join(top, f), CP) for f in files if f.endswith('.java')]
for n in names:
    src = os.path.join(NEW, n)
    s = open(src, encoding='utf-8', newline='').read()
    s = s.replace('import gnu.java.lang.CPStringBuilder;\n', '').replace('CPStringBuilder', 'StringBuffer')
    s = s.replace('StringBuilder', 'StringBuffer')
    s = s.replace('import gnu.classpath.SystemProperties;\n', '').replace('SystemProperties.getProperty', 'System.getProperty')
    # Type parameters
    s = re.sub(r'\b(Map|TreeMap|HashMap|Hashtable|Vector|ArrayList|Comparable|Enumeration|Class|Iterator|List|Stack)<[A-Za-z?][\w?, .]*>', r'\1', s)
    s = re.sub(r'((?:\w+(?:\(\))?\.)*\w+(?:\(\))?)\.contains\(("[^"]*")\)', r'(\1.indexOf(\2) >= 0)', s)
    open(os.path.join(CP, n), 'w', encoding='latin-1', errors='replace', newline='').write(s)

patch('javax/swing/text/html/StyleSheet.java', [
    ("    for (CSSStyle style : css)\n      {\n",
     "    for (Iterator i = css.iterator(); i.hasNext();)\n      {\n        CSSStyle style = (CSSStyle) i.next();\n"),
    ('public int compareTo(CSSStyle other)\n    {\n',
     'public int compareTo(Object o)\n    {\n      CSSStyle other = (CSSStyle) o;\n'),
    ('el = path.get(i)', 'el = (Element) path.get(i)'),
    ('el = path.get(0)', 'el = (Element) path.get(0)'),
    ('resolvedStyles.get(selector)', '(Style) resolvedStyles.get(selector)'),
    ('= linked.get(i)', '= (StyleSheet) linked.get(i)'),
    ('ss.css.get(j)', '(CSSStyle) ss.css.get(j)'),
    ('linked.toArray(linkedSS)', '(StyleSheet[]) linked.toArray(linkedSS)'),
])
patch('javax/swing/text/StyleContext.java', [
    ('public <T extends EventListener> T[] getListeners', 'public EventListener[] getListeners'),
])
patch('javax/swing/text/html/ViewAttributeSet.java', [
    ('atts.toArray(atts1)', '(AttributeSet[]) atts.toArray(atts1)'),
])
patch('javax/swing/text/html/HTML.java', [
    ('attrMap.get(attName', '(Attribute) attrMap.get(attName'),
    ('tagMap.get(tagName', '(Tag) tagMap.get(tagName'),
])
patch('javax/swing/text/html/HTMLDocument.java', [('parseStack.peek()', '(HTML.Tag) parseStack.peek()', 2)])
patch('javax/swing/text/html/parser/DTD.java', [
    ('= dtdHash.get(', '= (DTD) dtdHash.get('),
    ('return elements.get(', 'return (Element) elements.get('),
    ('return entityHash.get(', 'return (Entity) entityHash.get(', 2),
    ('= elementHash.get(', '= (Element) elementHash.get(', 2),
])
patch('gnu/javax/swing/text/html/parser/support/Parser.java', [
    ('= dtd.elementHash.get(', '= (Element) dtd.elementHash.get(', 2),
])
patch('gnu/javax/swing/text/html/parser/support/parameterDefaulter.java', [
    ('= dtd.elementHash.get(', '= (Element) dtd.elementHash.get('),
])

# ----- the UI of the text components -----

# It stays that of 0.92, which the simple text fields are tuned for. An
# editor pane has to be laid out for its width before its height is known.
patch('javax/swing/plaf/basic/BasicTextUI.java', [
    ("""	return view.getPreferredSpan(axis);

      return Integer.MAX_VALUE;
    }
""", """	return view.getPreferredSpan(axis);

      return Integer.MAX_VALUE;
    }

    public float getMinimumSpan(int axis)
    {
      return view == null ? 10 : view.getMinimumSpan(axis);
    }

    public float getMaximumSpan(int axis)
    {
      return Integer.MAX_VALUE;
    }

    public synchronized void setSize(float w, float h)
    {
      if (view != null)
        view.setSize(w, h);
    }

    /** There is no element, so there are no attributes */
    public javax.swing.text.AttributeSet getAttributes()
    {
      return null;
    }
"""),
    ("""    View v = getRootView(textComponent);

    float w = v.getPreferredSpan(View.X_AXIS);
    float h = v.getPreferredSpan(View.Y_AXIS);

    Insets i = c.getInsets();
""", """    View v = getRootView(textComponent);
    Insets i = c.getInsets();
    if (textComponent instanceof javax.swing.JEditorPane)
      {
        int width = c.getWidth() - i.left - i.right;
        int height = c.getHeight() - i.top - i.bottom;
        if (width > 0 && height > 0)
          v.setSize(width, height);
        else
          v.setSize(Integer.MAX_VALUE, Integer.MAX_VALUE);
      }

    float w = v.getPreferredSpan(View.X_AXIS);
    float h = v.getPreferredSpan(View.Y_AXIS);

"""),
    ("""    Insets i = c.getInsets();
    return new Dimension(i.left + i.right, i.top + i.bottom);
""", """    Insets i = c.getInsets();
    if (textComponent instanceof javax.swing.JEditorPane)
      {
        View v = getRootView(textComponent);
        return new Dimension((int) v.getMinimumSpan(View.X_AXIS) + i.left + i.right,
                             (int) v.getMinimumSpan(View.Y_AXIS) + i.top + i.bottom);
      }
    return new Dimension(i.left + i.right, i.top + i.bottom);
"""),
])

# ----- JTextArea with line wrap: WrappedPlainView -----

# A line knew its height only after it was drawn, so the lines below were
# drawn over it, and a line that was broken began with the space
F = 'javax/swing/text/WrappedPlainView.java'
s = read(F)
a = s.index('    Segment s = new Segment();\n    try\n')
b = s.index('    return pos;\n', a)
s = s[:a] + """    Segment s = getLineBuffer();
    try
      {
        getDocument().getText(p0, p1 - p0, s);
      }
    catch (BadLocationException ex)
      {
        return p1;
      }
    if (metrics == null)
      updateMetrics();
    int width = getWidth();
    if (width <= 0)
      return p1;
    int n = TabbedText.fitting(s, metrics, tabBase, tabBase + width, this, p0,
                               false);
    if (n < s.count)
      {
        int i = n;
        if (wordWrap)
          while (i >= 0 && s.array[s.offset + i] > ' ')
            i--;
        // A word that is longer than the line is broken anywhere
        n = wordWrap && i >= 0 ? i + 1 : Math.max(n, 1);
      }
    int pos = p0 + n;
""" + s[b:]
write(F, s)
patch(F, [
    ('Utilities.drawTabbedText(segment, x, y, g, this, p0)',
     'draw(segment, x, y, g, p0)', 2),
    ('Utilities.getTabbedTextWidth(s, metrics, rect.x,', 'TabbedText.width(s, metrics, rect.x,'),
    ("""              int offset = Utilities.getTabbedTextOffset(s, metrics, rect.x,
                                                   (int) x,
                                                   WrappedPlainView.this,
                                                   currLineStart);
""", """              int offset = currLineStart
                + TabbedText.fitting(s, metrics, rect.x, (int) x,
                                     WrappedPlainView.this, currLineStart,
                                     true);
"""),
    ("""    int numLines = 1;
""", """    int numLines = 1;

    /** The width that numLines was counted for */
    private int linesWidth;
"""),
    ("""          return numLines * metrics.getHeight();
""", """          int width = WrappedPlainView.this.getWidth();
          if (width != linesWidth)
            {
              linesWidth = width;
              numLines = determineNumLines();
            }
          return numLines * metrics.getHeight();
"""),
])
end_of(F, """
  private int draw(Segment s, int x, int y, Graphics g, int p0)
  {
    TabbedText.draw(s, metrics, x, y, g, this, p0);
    return x + TabbedText.width(s, metrics, x, this, p0);
  }
""")

# The height depends on the width that the text area has already
patch('javax/swing/JTextArea.java', [
    ("""    View view = getUI().getRootView(this);
""", """    View view = getUI().getRootView(this);
    java.awt.Insets in = getInsets();
    if (getLineWrap() && getWidth() > in.left + in.right)
      view.setSize(getWidth() - in.left - in.right,
                   Math.max(getHeight() - in.top - in.bottom, 1));
"""),
])

# ----- pieces of text: GlyphView -----

# There is no TextLayout here, and Utilities (0.92) counts from another place
# than that of 0.98: see classpath/javax/swing/text/TabbedText.java
F = 'javax/swing/text/GlyphView.java'
s = read(F)
a = s.index('  private static class J2DGlyphPainter')
a = s.rindex('  /**\n', 0, a)
b = s.index('  static class DefaultGlyphPainter', a)
b = s.rindex('  /**\n', 0, b)
s = s[:a] + s[b:]
a = s.index('        if ("true".equals(')
b = s.index('      }\n  }\n', a)
s = s[:a] + '        glyphPainter = new DefaultGlyphPainter();\n' + s[b:]
write(F, s)
patch(F, [
    # The text before the part that is drawn counts, not that part
    ("""      Segment txt = view.getText(p0, p1);

      // Find out the X location at which we have to paint.
      int x = r.x;
      int p = view.getStartOffset();
      if (p != p0)
        {
          int width = Utilities.getTabbedTextWidth(txt, fontMetrics,x, tabEx,
                                                   p);
          x += width;
        }
""", """      // Find out the X location at which we have to paint.
      int x = r.x;
      int p = view.getStartOffset();
      if (p != p0)
        x += TabbedText.width(view.getText(p, p0), fontMetrics, x, tabEx, p);
      Segment txt = view.getText(p0, p1);
"""),
    ('Utilities.drawTabbedText(txt, x, y, g, tabEx, p0);', 'TabbedText.draw(txt, fontMetrics, x, y, g, tabEx, p0);'),
    ('Utilities.getTabbedTextWidth(', 'TabbedText.width(', 2),
    # A fragment does not start where its element does
    ('Segment txt = view.getText(el.getStartOffset(), pos);', 'Segment txt = view.getText(view.getStartOffset(), pos);'),
    ('Utilities.getTabbedTextOffset(txt,', 'TabbedText.fitting(txt,'),
    ("""      Segment s = v.getText(p0, p1);
      int offset = Utilities.getTabbedTextOffset(s, fontMetrics, r.x, (int) x,
                                                 te, p0);
""", """      updateFontMetrics(v);
      Segment s = v.getText(p0, p1);
      int offset = TabbedText.fitting(s, fontMetrics, r.x, (int) x, te, p0, true);
"""),
    ("""  protected void checkPainter()
""", """  /** Returns the width of the longest word */
  float longestWord()
  {
    return TabbedText.longestWord(getText(getStartOffset(), getEndOffset()),
                                  getContainer().getFontMetrics(getFont()));
  }

  protected void checkPainter()
"""),
])
# The least width of a paragraph was 0, so the columns of a table got no
# more than the paddings of the cells
patch('javax/swing/text/FlowView.java', [
    ("""          else if (! wrap)
            {
              max = Math.max(min, max);
              wrap = true;
              min = 0;
            }
""", """          else
            {
              if (! wrap)
                {
                  max = Math.max(min, max);
                  wrap = true;
                  min = 0;
                }
              if (axis == X_AXIS && v instanceof GlyphView)
                max = Math.max(max, ((GlyphView) v).longestWord());
            }
"""),
    ("              min += v.getPreferredSpan(axis);\n", "              min += v.getMinimumSpan(axis);\n"),
])

# ----- the look of HTML -----

patch('javax/swing/text/html/HRuleView.java', [
    # The two lines were drawn aslant
    ("""    int w = bounds.x + bounds.width;
""", """    int w = bounds.x + bounds.width - 1;
"""),
    ("""    g.drawLine(x, y++, w, h++);
    g.setColor(Color.lightGray);    
    g.drawLine(x, y, w, h);
""", """    g.fillRect(x, h, w - x + 1, 1);
    g.setColor(Color.white);
    g.fillRect(x, h + 1, w - x + 1, 1);
"""),
    ("""  /**
   * Returns the same values as {@link #getMaximumSpan(int)}
   */
""", """  /** As narrow as the rest wants it */
  public float getMinimumSpan(int axis)
  {
    return axis == X_AXIS ? 1 : HEIGHT;
  }

  /**
   * Returns the same values as {@link #getMaximumSpan(int)}
   */
"""),
])
# Headings had the size of the text; now the sizes are those of the JDK.
# <big> made the text smaller.
patch('gnu/javax/swing/text/html/css/FontSize.java', [
    ("""  private static final double[] SCALE = {0.8, 0.9, 1.0, 1.2, 1.4, 1.6, 1.8 };
""", """  public static final int[] SIZES = {8, 10, 12, 14, 18, 24, 36};
"""),
    ('DEFAULT_FONT_SIZE = 12;', 'DEFAULT_FONT_SIZE = 14;'),
    ('if (value.equals("xx-small") || value.equals("x-small"))\n      index = 0;\n    else if (value.equals("small"))\n      index = 1;',
     'if (value.equals("xx-small"))\n      index = 0;\n    else if (value.equals("x-small"))\n      index = 1;\n    else if (value.equals("small"))\n      index = 2;'),
    ('else if (value.equals("medium"))\n      index = 2;', 'else if (value.equals("medium"))\n      index = 3;'),
    ('else if (value.equals("large"))\n      index = 3;', 'else if (value.equals("large"))\n      index = 4;'),
    ('else if (value.equals("x-large"))\n      index = 4;', 'else if (value.equals("x-large"))\n      index = 5;'),
    ('else if (value.equals("xx-large"))\n      index = 5;\n    else\n      index = 2;', 'else if (value.equals("xx-large"))\n      index = 6;\n    else\n      index = 3;'),
    ('    double scale = SCALE[index];\n', ''),
    ('(int) (scale * DEFAULT_FONT_SIZE)', 'SIZES[index]'),
    ("""  private int mapLarger(int par)
  {
    return (int) (par * 0.9);
""", """  private int mapLarger(int par)
  {
    return (int) (par * 1.2);
"""),
])
F = 'javax/swing/text/html/StyleSheet.java'
s = read(F)
a = s.index('  private int getFontSize(AttributeSet atts)')
s = s[:a] + s[a:].replace('int size = 12;', 'int size = FontSize.DEFAULT_FONT_SIZE;', 1).replace('int parSize = 12;', 'int parSize = FontSize.DEFAULT_FONT_SIZE;', 1)
write(F, s)
patch(F, [
    ("""    // TODO: Convert font family.
    String family = "SansSerif";
""", """    String family = "SansSerif";
    Object names = a.getAttribute(CSS.Attribute.FONT_FAMILY);
    if (names != null)
      {
        String n = names.toString().toLowerCase(java.util.Locale.ENGLISH);
        if (n.indexOf("mono") >= 0 || n.indexOf("courier") >= 0)
          {
            // Then text of the common size gets the font of the windows
            family = "Monospaced";
            realSize = realSize * 12 / FontSize.DEFAULT_FONT_SIZE;
          }
        else if (n.indexOf("times") >= 0)
          family = "Serif";
      }
    // Up to 13 this is the font of the windows, mostly topaz 8, which is
    // wider than the smallest font of the disk
    if (realSize < 14 && ! "Monospaced".equals(family))
      realSize = 14;
"""),
])
patch(F, [
    # The attributes of the older HTML
    ("""    // TODO: Add more mappings.
    return cssAttr;
""", """    o = htmlAttrSet.getAttribute(HTML.Attribute.BGCOLOR);
    if (o != null)
      cssAttr = addColor(cssAttr, CSS.Attribute.BACKGROUND_COLOR, o);
    if (tag == HTML.Tag.BODY)
      {
        o = htmlAttrSet.getAttribute(HTML.Attribute.TEXT);
        if (o != null)
          cssAttr = addColor(cssAttr, CSS.Attribute.COLOR, o);
      }
    o = htmlAttrSet.getAttribute(HTML.Tag.FONT);
    if (o instanceof AttributeSet)
      {
        AttributeSet font = (AttributeSet) o;
        o = font.getAttribute(HTML.Attribute.COLOR);
        if (o != null)
          cssAttr = addColor(cssAttr, CSS.Attribute.COLOR, o);
        o = font.getAttribute(HTML.Attribute.FACE);
        if (o != null)
          cssAttr = addAttribute(cssAttr, CSS.Attribute.FONT_FAMILY, o);
        o = font.getAttribute(HTML.Attribute.SIZE);
        if (o != null)
          {
            // 1 to 7, or +1, -1 from the common size 3
            String size = o.toString().trim();
            try
              {
                int n = Integer.parseInt(size.startsWith("+") ? size.substring(1) : size);
                if (size.startsWith("+") || size.startsWith("-"))
                  n += 3;
                n = Math.max(1, Math.min(7, n));
                cssAttr = addAttribute(cssAttr, CSS.Attribute.FONT_SIZE,
                                       new FontSize(FontSize.SIZES[n - 1] + "pt"));
              }
            catch (NumberFormatException e)
              {
                // The size stays what it is
              }
          }
      }
    return cssAttr;
  }

  private AttributeSet addColor(AttributeSet a, CSS.Attribute key, Object name)
  {
    String s = name.toString().trim();
    if (s.length() == 0)
      return a;
    CSSColor c = new CSSColor(s);
    if (c.getValue() == null && s.length() == 6)
      c = new CSSColor("#" + s);
    return c.getValue() == null ? a : addAttribute(a, key, c);
"""),
    # Numbers for <ol>; a point as wide as it is high on a screen with
    # narrow pixels
    ("""          g.fillOval(centerX - 3, centerY - 3, 6, 6);
""", """          String kind = null;
          if (itemView.getElement() != null)
            {
              Object o = itemView.getElement().getAttributes()
                .getAttribute(HTML.Attribute.TYPE);
              if (o == null)
                o = v.getElement().getAttributes().getAttribute(HTML.Attribute.TYPE);
              if (o != null)
                kind = o.toString();
            }
          boolean ordered = v.getElement() != null && HTML.Tag.OL
            == v.getElement().getAttributes().getAttribute(StyleConstants.NameAttribute);
          if (! ordered)
            {
              if (! "none".equals(type))
                g.fillRect(centerX - 3, centerY - 1, 6, 3);
              return;
            }
          int number = 1;
          Object first = v.getElement().getAttributes().getAttribute("start");
          try
            {
              if (first != null)
                number = Integer.parseInt(first.toString().trim());
            }
          catch (NumberFormatException e)
            {
              // Then it starts with 1
            }
          number += item;
          String text = String.valueOf(number);
          if (("a".equals(kind) || "A".equals(kind)) && number > 0 && number <= 26)
            text = String.valueOf((char) (kind.charAt(0) + number - 1));
          text += ".";
          java.awt.Font font = styleSheet.getFont(viewAtts);
          java.awt.FontMetrics fm = g.getFontMetrics(font);
          g.setFont(font);
          g.drawString(text, (int) x - 6 - fm.stringWidth(text),
                       centerY - fm.getHeight() / 2 + fm.getAscent());
"""),
])
# "ff0000" without a hash, and #f00
patch('gnu/javax/swing/text/html/css/CSSColor.java', [
    ("""        String hexVal = val1.substring(1).trim();
""", """        String hexVal = val1.substring(1).trim();
        if (hexVal.length() == 3)
          hexVal = "" + hexVal.charAt(0) + hexVal.charAt(0) + hexVal.charAt(1)
            + hexVal.charAt(1) + hexVal.charAt(2) + hexVal.charAt(2);
"""),
])
# default.css is made for letters twice as high
F = 'resource/javax/swing/text/html/default.css'
s = open(os.path.join(NEW, F), encoding='latin-1').read()
s = re.sub(r'(margin-(?:top|bottom)|padding-(?:top|bottom)): (\d+)px',
           lambda m: '%s: %dpx' % (m.group(1), int(m.group(2)) // 2), s)
os.makedirs(os.path.join(CP, os.path.dirname(F)), exist_ok=True)
write(F, s)

# A page is loaded by a thread of its own and shown when it is complete: the
# old one stays until then, and nothing is laid out again and again. The
# priority says if there is such a thread; that was missing in 0.92.
patch('javax/swing/text/AbstractDocument.java', [
    ("""  public int getAsynchronousLoadPriority()
  {
    return 0;
""", """  public int getAsynchronousLoadPriority()
  {
    Object o = getProperty("load priority");
    return o instanceof Integer ? ((Integer) o).intValue() : -1;
"""),
    ("""  public void setAsynchronousLoadPriority(int p)
  {
    // TODO: Implement this properly.
""", """  public void setAsynchronousLoadPriority(int p)
  {
    putProperty("load priority", p >= 0 ? new Integer(p) : null);
"""),
])
F = 'javax/swing/JEditorPane.java'
patch(F, [
    ("""    return loader != null ? loader.page : null;
""", """    Object o = getDocument().getProperty(Document.StreamDescriptionProperty);
    return o instanceof URL ? (URL) o : null;
"""),
    ("""    public void run()
    {
      try
        {
          read(in, doc);
        }
      catch (IOException ex)
        {
          UIManager.getLookAndFeel().provideErrorFeedback(JEditorPane.this);
        }
      finally
        {
          if (SwingUtilities.isEventDispatchThread())
            firePropertyChange("page", old, page);
          else
            {
              SwingUtilities.invokeLater(new Runnable()
              {
                public void run()
                {
                  firePropertyChange("page", old, page);
                }
              });
            }
         }
     }
""", """    public void run()
    {
      try
        {
          BufferedInputStream b = new BufferedInputStream(in);
          String cs = charset != null ? charset : findCharset(b);
          Reader r;
          try
            {
              r = cs != null ? new InputStreamReader(b, cs) : new InputStreamReader(b);
            }
          catch (java.io.UnsupportedEncodingException e)
            {
              r = new InputStreamReader(b);
            }
          kit.read(r, doc, 0);
          r.close();
        }
      catch (IOException ex)
        {
          if (in.cancelled)
            return;
          UIManager.getLookAndFeel().provideErrorFeedback(JEditorPane.this);
        }
      catch (BadLocationException ex)
        {
          UIManager.getLookAndFeel().provideErrorFeedback(JEditorPane.this);
        }
      Runnable show = new Runnable()
        {
          public void run()
          {
            if (in.cancelled)
              return;
            setDocument(doc);
            firePropertyChange("page", old, page);
            // The new size is known after the layout that is waiting now
            SwingUtilities.invokeLater(new Runnable()
              {
                public void run()
                {
                  if (page.getRef() != null)
                    scrollToReference(page.getRef());
                  else
                    scrollRectToVisible(new java.awt.Rectangle(0, 0, 1, 1));
                }
              });
          }
        };
      if (SwingUtilities.isEventDispatchThread())
        show.run();
      else
        SwingUtilities.invokeLater(show);
    }

    /** The character set that the page names in its first lines */
    private String findCharset(BufferedInputStream b) throws IOException
    {
      byte[] start = new byte[1024];
      b.mark(start.length);
      int n = 0;
      while (n < start.length)
        {
          int k = b.read(start, n, start.length - n);
          if (k <= 0)
            break;
          n += k;
        }
      b.reset();
      return charsetOf(new String(start, 0, n, "ISO-8859-1"));
    }
"""),
    ("""    PageLoader(Document doc, InputStream in, URL old, URL page)
    {
""", """    private EditorKit kit = editorKit;
    private String charset = pageCharset;
    PageLoader(Document doc, InputStream in, URL old, URL page)
    {
"""),
    ("""    // URLs on the same file with different anchors.
    if (old == null || ! old.sameFile(page))
      {
""", """    // URLs on the same file with different anchors.
    if (old != null && old.sameFile(page))
      {
        if (loader != null)
          loader.cancel();
        if (page.getRef() != null)
          scrollToReference(page.getRef());
        else
          scrollRectToVisible(new java.awt.Rectangle(0, 0, 1, 1));
      }
    else
      {
"""),
    ("""                // Load asynchronously.
                setDocument(doc);
""", """                // Load asynchronously.
"""),
    ("""                // Load synchronously.
                loader.run();
                setDocument(doc);
""", """                // Load synchronously.
                loader.run();
"""),
    ("""    String type = conn.getContentType();
    if (type != null)
      setContentType(type);
""", """    String type = conn.getContentType();
    pageCharset = type != null ? charsetOf(type) : null;
    if (type != null)
      setContentType(type);
"""),
    ("""  protected InputStream getStream(URL page)
""", """  private String pageCharset;

  static String charsetOf(String s)
  {
    int i = s.toLowerCase(java.util.Locale.ENGLISH).indexOf("charset=");
    if (i < 0)
      return null;
    i += 8;
    if (i < s.length() && (s.charAt(i) == '"' || s.charAt(i) == '\\''))
      i++;
    int end = i;
    while (end < s.length() && (Character.isLetterOrDigit(s.charAt(end))
                                || "-_:.".indexOf(s.charAt(end)) >= 0))
      end++;
    return end > i ? s.substring(i, end) : null;
  }

  protected InputStream getStream(URL page)
"""),
    ("""  public String getText()
  {
    return super.getText();
""", """  public String getText()
  {
    // In the form of the editor kit: with the tags for HTML
    try
      {
        java.io.StringWriter w = new java.io.StringWriter();
        getEditorKit().write(w, getDocument(), 0, getDocument().getLength());
        return w.toString();
      }
    catch (IOException e)
      {
        return null;
      }
    catch (BadLocationException e)
      {
        return null;
      }
"""),
    ("""  public void scrollToReference(String reference)
  {
    // TODO: Implement this properly.
""", """  public void scrollToReference(String reference)
  {
    if (! (getDocument() instanceof HTMLDocument))
      return;
    javax.swing.text.ElementIterator i
      = new javax.swing.text.ElementIterator(getDocument());
    javax.swing.text.Element e;
    while ((e = i.next()) != null)
      {
        javax.swing.text.AttributeSet a = e.getAttributes();
        Object link = a.getAttribute(javax.swing.text.html.HTML.Tag.A);
        Object name = a.getAttribute(javax.swing.text.html.HTML.Attribute.ID);
        if (! reference.equals(name) && link instanceof javax.swing.text.AttributeSet)
          {
            a = (javax.swing.text.AttributeSet) link;
            name = a.getAttribute(javax.swing.text.html.HTML.Attribute.NAME);
            if (! reference.equals(name))
              name = a.getAttribute(javax.swing.text.html.HTML.Attribute.ID);
          }
        if (reference.equals(name))
          {
            try
              {
                java.awt.Rectangle r = modelToView(e.getStartOffset());
                if (r != null)
                  {
                    // Up to the top of the window
                    r.height = Math.max(r.height, getVisibleRect().height);
                    scrollRectToVisible(r);
                  }
              }
            catch (BadLocationException ex)
              {
                // Not in this document
              }
            return;
          }
      }
"""),
])

# ----- images -----

# The observer took itself off after the size was known, so an image was never
# painted when it was complete. Until then it takes the room of its
# attributes; if it cannot be loaded, the text of ALT is shown.
patch('javax/swing/text/html/ImageView.java', [
    ("""      if (widthChanged || heightChanged)
        safePreferenceChanged(ImageView.this, widthChanged, heightChanged);
      boolean ret = (flags & ALLBITS) != 0;
      return ret;
""", """      if ((flags & ERROR) != 0)
        failed = widthChanged = heightChanged = true;
      if (widthChanged || heightChanged)
        safePreferenceChanged(ImageView.this, widthChanged, heightChanged);
      if ((flags & (ALLBITS | FRAMEBITS | ERROR)) != 0)
        {
          java.awt.Component c = getContainer();
          Rectangle r = painted;
          if (c != null && r != null)
            c.repaint(r.x, r.y, r.width, r.height);
          // The page has been left: no more frames of an animation
          if ((flags & FRAMEBITS) != 0 && (c == null || ! c.isShowing()))
            return false;
        }
      return (flags & (ALLBITS | ERROR | ABORT)) == 0;
"""),
    ("""  boolean loadOnDemand;
""", """  boolean loadOnDemand;

  /** The image cannot be loaded */
  private boolean failed;

  /** Where it was painted, for the following frames of an animation */
  private Rectangle painted;

  private boolean hasSize(Image i)
  {
    return ! failed && i != null && i.getWidth(observer) > 0
           && i.getHeight(observer) > 0;
  }

  private String altText()
  {
    Object o = getElement().getAttributes().getAttribute(Attribute.ALT);
    String s = o != null ? o.toString().trim() : "";
    return failed && s.length() > 0 ? s : null;
  }

  private java.awt.Font altFont()
  {
    return getStyleSheet().getFont(getAttributes());
  }
"""),
    ("""          return spans[axis].getValue();
        else if (image != null)
          return image.getWidth(getContainer());
        else
          return getNoImageIcon().getIconWidth();
""", """          return spans[axis].getValue();
        else if (hasSize(image))
          return spans[Y_AXIS] == null ? image.getWidth(observer)
            : spans[Y_AXIS].getValue() * image.getWidth(observer)
              / image.getHeight(observer);
        else if (altText() != null)
          return Toolkit.getDefaultToolkit().getFontMetrics(altFont())
            .stringWidth(altText()) + 4;
        else
          return getNoImageIcon().getIconWidth();
"""),
    ("""          return spans[axis].getValue();
        else if (image != null)
          return image.getHeight(getContainer());
        else
          return getNoImageIcon().getIconHeight();
""", """          return spans[axis].getValue();
        else if (hasSize(image))
          return spans[X_AXIS] == null ? image.getHeight(observer)
            : spans[X_AXIS].getValue() * image.getHeight(observer)
              / image.getWidth(observer);
        else if (altText() != null)
          return Toolkit.getDefaultToolkit().getFontMetrics(altFont())
            .getHeight() + 2;
        else
          return getNoImageIcon().getIconHeight();
"""),
    ("""    if (image != null)
      {
        g.drawImage(image, r.x, r.y, r.width, r.height, observer);
      }
    else
""", """    painted = new Rectangle(r);
    if (hasSize(image))
      {
        g.drawImage(image, r.x, r.y, r.width, r.height, observer);
      }
    else if (altText() != null)
      {
        java.awt.Font f = altFont();
        java.awt.Shape clip = g.getClip();
        g.clipRect(r.x, r.y, r.width, r.height);
        g.setFont(f);
        g.setColor(getStyleSheet().getForeground(getAttributes()));
        g.drawRect(r.x, r.y, r.width - 1, r.height - 1);
        g.drawString(altText(), r.x + 2,
                     r.y + 1 + g.getFontMetrics(f).getAscent());
        g.setClip(clip);
      }
    else
"""),
    # What follows moves, too, but nobody painted it again
    ("""            preferenceChanged(v, width, height);
""", """            preferenceChanged(v, width, height);
            java.awt.Component c = getContainer();
            if (c != null)
              c.repaint();
"""),
    ("""        tk.prepareImage(newImage, -1, -1, observer);
""", ""),
    ("""        if (haveWidth || haveHeight)
          tk.prepareImage(newIm, width, height, observer);
        else
          tk.prepareImage(newIm, -1, -1, observer);
""", """        tk.prepareImage(newIm, -1, -1, observer);
"""),
])

# ----- small things -----

patch('javax/swing/text/html/HTMLDocument.java', [
    ("""    return baseURL;
""", """    if (baseURL == null)
      {
        Object o = getProperty(StreamDescriptionProperty);
        if (o instanceof URL)
          return (URL) o;
      }
    return baseURL;
"""),
    ("""new URL(baseURL, href)""", """new URL(getBase(), href)"""),
    ("""        baseTarget = (String) a.getAttribute(HTML.Attribute.TARGET);
""", """        if (a.getAttribute(HTML.Attribute.TARGET) != null)
          baseTarget = (String) a.getAttribute(HTML.Attribute.TARGET);
        Object href = a.getAttribute(HTML.Attribute.HREF);
        if (href != null)
          try
            {
              setBase(new URL(getBase(), href.toString()));
            }
          catch (java.net.MalformedURLException e)
            {
              // The address of the page is used
            }
"""),
    ("""            if (attrs.getAttribute(HTML.Attribute.SELECTED) != null)
""", """            if (attrs.getAttribute(HTML.Attribute.CHECKED) != null)
"""),
    # A line of its own for <hr>
    ("""        addSpecialElement(t, a);
      }
    }
""", """        if (t == HTML.Tag.HR && inImpliedParagraph())
          blockClose(HTML.Tag.IMPLIED);
        addSpecialElement(t, a);
        if (t == HTML.Tag.HR && inImpliedParagraph())
          blockClose(HTML.Tag.IMPLIED);
      }
    }
"""),
])
patch('javax/swing/text/GlyphView.java', [
    ("""            yTmp -= (int) glyphPainter.getAscent(this);
""", """            yTmp -= (int) (glyphPainter.getAscent(this) / 3);
"""),
])
# <a name=...> is not a link
patch('javax/swing/text/html/ViewAttributeSet.java', [
    ("""            if (key instanceof HTML.Tag)
""", """            if (key == HTML.Tag.A)
              {
                Object a = elAtts.getAttribute(key);
                if (a instanceof AttributeSet
                    && ((AttributeSet) a).getAttribute(HTML.Attribute.HREF) == null)
                  continue;
              }
            if (key instanceof HTML.Tag)
"""),
])
# The colour of the page also around the text
patch('javax/swing/text/html/BlockView.java', [
    ("""    painter.paint(g, rect.x, rect.y, rect.width, rect.height, this);
    super.paint(g, a);
""", """    if (getElement().getAttributes().getAttribute(
          javax.swing.text.StyleConstants.NameAttribute) == HTML.Tag.BODY)
      {
        Object o = getAttributes().getAttribute(CSS.Attribute.BACKGROUND_COLOR);
        java.awt.Component c = getContainer();
        if (c != null && getStyleSheet().getBackground(getAttributes()) != null
            && o != null)
          {
            g.setColor(getStyleSheet().getBackground(getAttributes()));
            Rectangle clip = g.getClipBounds();
            if (clip == null)
              clip = new Rectangle(0, 0, c.getWidth(), c.getHeight());
            g.fillRect(clip.x, clip.y, clip.width, clip.height);
          }
      }
    painter.paint(g, rect.x, rect.y, rect.width, rect.height, this);
    super.paint(g, a);
"""),
])
# Not beyond the end of the view
patch('javax/swing/JViewport.java', [
    ("""      pos.x = contentRect.x;
    setViewPosition(pos);
""", """      pos.x = contentRect.x;
    pos.x = Math.max(0, Math.min(pos.x, view.getWidth() - portBounds.width));
    pos.y = Math.max(0, Math.min(pos.y, view.getHeight() - portBounds.height));
    setViewPosition(pos);
"""),
])

# An option without </option>: the text after the list became its name.
# <a name=...></a> has no text to hang on to: the next one takes it.
patch('javax/swing/text/html/HTMLDocument.java', [
    ("""            option.setLabel(new String(data));
""", """            option.setLabel(option.getLabel() == null ? new String(data).trim()
                            : option.getLabel() + new String(data));
"""),
    ("""                selectModel = null;
""", """                selectModel = null;
                option = null;
"""),
    ("""          a.addAttribute(HTML.Attribute.PSEUDO_CLASS, "link");
""", """          a.addAttribute(HTML.Attribute.PSEUDO_CLASS, "link");
        if (t == HTML.Tag.A && a.getAttribute(HTML.Attribute.NAME) != null
            && a.getAttribute(HTML.Attribute.HREF) == null)
          anchor = a.getAttribute(HTML.Attribute.NAME);
"""),
    ("""    public class CharacterAction extends TagAction
""", """    /** The name of an anchor for the next text */
    private Object anchor;

    public class CharacterAction extends TagAction
"""),
    ("""      attributes = ctx.addAttribute(attributes, StyleConstants.NameAttribute,
                                    HTML.Tag.CONTENT);
""", """      attributes = ctx.addAttribute(attributes, StyleConstants.NameAttribute,
                                    HTML.Tag.CONTENT);
      if (anchor != null)
        {
          attributes = ctx.addAttribute(attributes, HTML.Attribute.ID, anchor);
          anchor = null;
        }
"""),
])
# Pictures and controls stand on the line of the text, not below it
patch('javax/swing/text/html/ImageView.java', [
    ("""    // Default is top left aligned.
    if (al == null)
      return 0.0f;
""", """    if (al == null)
      return axis == View.X_AXIS ? 0.0f : 1.0f;
"""),
])
end_of('javax/swing/text/html/FormView.java', """
  public float getAlignment(int axis)
  {
    float h = axis == Y_AXIS ? getPreferredSpan(axis) : 0;
    // Below the text of a control: the frame and the room for a "g"
    return h > 4 ? (h - 4) / h : super.getAlignment(axis);
  }
""")

patch('javax/swing/plaf/basic/BasicTextUI.java', [
    ('    return viewToModel(t, pt, null);', '    return viewToModel(t, pt, new Position.Bias[1]);'),
])

patch('javax/swing/text/html/HTMLDocument.java', [
    ("""      public void start(HTML.Tag t, MutableAttributeSet a)
        throws NotImplementedException
      {
        // FIXME: Implement.
      }
      
      /**
       * Called when an end tag is seen for one of the types of tags associated
       * with this Action.
       */
      public void end(HTML.Tag t)
        throws NotImplementedException
      {
        // FIXME: Implement.
      } 
    }    
    
    public HTMLReader(int offset)
""", """      public void start(HTML.Tag t, MutableAttributeSet a)
      {
        titleText = new StringBuffer();
      }
      
      /**
       * Called when an end tag is seen for one of the types of tags associated
       * with this Action.
       */
      public void end(HTML.Tag t)
      {
        if (titleText != null)
          putProperty(TitleProperty, titleText.toString().trim());
        titleText = null;
      } 
    }    
    
    /** The text of the title, null: not in it */
    private StringBuffer titleText;

    public HTMLReader(int offset)
"""),
    ("""          if (inTextArea)
            textAreaContent(data);
""", """          if (titleText != null)
            titleText.append(data);
          else if (inTextArea)
            textAreaContent(data);
"""),
])

# ----- links -----

# A program was only told about a click, not when the mouse is over a link,
# and a click anywhere to the right of a link counted. The styles for the link
# under the mouse and for a visited one (not in Java 1.4 either) changed the
# document each time, with a new layout of the page: left out.
F = 'javax/swing/text/html/HTMLEditorKit.java'
s = read(F)
a = s.index("      public void mouseClicked(MouseEvent e)\n      {\n        JEditorPane editor")
b = s.index('      /**\n       * Dispatched when the mouse is dragged', a)
s = s[:a] + """      public void mouseClicked(MouseEvent e)
      {
        JEditorPane editor = (JEditorPane) e.getSource();
        if (! editor.isEditable() && SwingUtilities.isLeftMouseButton(e))
          {
            Element el = linkAt(editor, e.getPoint());
            if (el != null)
              fire(editor, el, HyperlinkEvent.EventType.ACTIVATED);
          }
      }

      /** The element with a link at a place of the window, or null */
      private static Element linkAt(JEditorPane editor, Point p)
      {
        if (! (editor.getDocument() instanceof HTMLDocument))
          return null;
        HTMLDocument doc = (HTMLDocument) editor.getDocument();
        int pos = editor.viewToModel(p);
        if (pos < 0)
          return null;
        Element el = doc.getCharacterElement(pos);
        Object a = el.getAttributes().getAttribute(HTML.Tag.A);
        if (! (a instanceof AttributeSet)
            || ((AttributeSet) a).getAttribute(HTML.Attribute.HREF) == null)
          return null;
        // The nearest position is also found from the margin
        try
          {
            java.awt.Rectangle r = editor.modelToView(pos);
            java.awt.Rectangle next = editor.modelToView(pos + 1);
            if (r == null || p.y < r.y || p.y >= r.y + r.height)
              return null;
            int right = r.x + r.width;
            if (next != null && next.y == r.y)
              right = Math.max(right, next.x);
            return p.x < right + 4 && p.x >= r.x - 16 ? el : null;
          }
        catch (BadLocationException e)
          {
            return null;
          }
      }

      private void fire(JEditorPane editor, Element el,
                        HyperlinkEvent.EventType type)
      {
        AttributeSet a = (AttributeSet) el.getAttributes()
          .getAttribute(HTML.Tag.A);
        editor.fireHyperlinkUpdate(
          createHyperlinkEvent(editor, (HTMLDocument) el.getDocument(),
                               a.getAttribute(HTML.Attribute.HREF).toString(),
                               a, el, type));
      }

""" + s[b:]
a = s.index("      public void mouseMoved(MouseEvent e)\n      {\n        JEditorPane editor")
b = s.index("      /**\n       * If the given position represents a link", a)
s = s[:a] + """      public void mouseMoved(MouseEvent e)
      {
        JEditorPane editor = (JEditorPane) e.getSource();
        if (editor.isEditable()
            || ! (editor.getEditorKit() instanceof HTMLEditorKit))
          return;
        HTMLEditorKit kit = (HTMLEditorKit) editor.getEditorKit();
        Element el = linkAt(editor, e.getPoint());
        if (el != lastAnchorElement)
          {
            Element last = lastAnchorElement;
            lastAnchorElement = el;
            // Not for one of the page before this one
            if (last != null && last.getDocument() == editor.getDocument())
              fire(editor, last, HyperlinkEvent.EventType.EXITED);
            if (el != null)
              fire(editor, el, HyperlinkEvent.EventType.ENTERED);
          }
        Cursor c = el != null ? kit.getLinkCursor() : kit.getDefaultCursor();
        if (editor.getCursor() != c)
          editor.setCursor(c);
      }

""" + s[b:]
a = s.index("      protected void activateLink(int pos, JEditorPane editor)")
b = s.index("      /**\n       * Creates a HyperlinkEvent", a)
s = s[:a] + """      protected void activateLink(int pos, JEditorPane editor)
      {
        if (! (editor.getDocument() instanceof HTMLDocument))
          return;
        Element el = ((HTMLDocument) editor.getDocument()).getCharacterElement(pos);
        Object a = el.getAttributes().getAttribute(HTML.Tag.A);
        if (a instanceof AttributeSet
            && ((AttributeSet) a).getAttribute(HTML.Attribute.HREF) != null)
          fire(editor, el, HyperlinkEvent.EventType.ACTIVATED);
      }

""" + s[b:]
write(F, s)
patch(F, [
    ("""                                                  AttributeSet anchor,
                                                  Element el)
""", """                                                  AttributeSet anchor,
                                                  Element el,
                                                  HyperlinkEvent.EventType type)
"""),
    ("""                                            HyperlinkEvent.EventType.ACTIVATED,
                                            url, href, el, target);
""", """                                            type, url, href, el, target);
"""),
    ("""new HyperlinkEvent(editor, HyperlinkEvent.EventType.ACTIVATED,
""", """new HyperlinkEvent(editor, type,
"""),
])

patch('javax/swing/text/html/FormView.java', [
    ("""    // TODO: Implement the others. radio, checkbox and file.
""", """    else if ((type.equals("checkbox") || type.equals("radio"))
             && model instanceof ButtonModel && ((ButtonModel) model).isSelected())
      {
        value = (String) atts.getAttribute(HTML.Attribute.VALUE);
        if (value == null)
          value = "on";
      }
"""),
])

# ----- speed -----

# The parser: classpath/de/jamiga/swing/HtmlParser.java. That of Classpath is
# only used for a DTD that a program has made itself.
patch('javax/swing/text/html/HTMLEditorKit.java', [
    ('        parser = new GnuParserDelegator(HTML_401F.getInstance());', '        parser = new de.jamiga.swing.HtmlParser();'),
])
patch('javax/swing/text/html/parser/ParserDelegator.java', [
    ('  private static DTD dtd = HTML_401F.getInstance();', '  /** null: HTML as it is, see HtmlParser */\n  private static DTD dtd;'),
    ('    dtd = HTML_401F.getInstance();', '    dtd = null;'),
    ("""    callBack = a_callback;

""", """    callBack = a_callback;

    if (dtd == null)
      {
        new de.jamiga.swing.HtmlParser().parse(reader, a_callback, ignoreCharSet);
        try
          {
            callBack.flush();
          }
        catch (BadLocationException ex)
          {
            throw new IOException(ex.getMessage());
          }
        return;
      }

"""),
])
patch('javax/swing/text/html/HTMLDocument.java', [
    ("""          if (titleText != null)
            titleText.append(data);
""", """          data = de.jamiga.swing.HtmlParser.display(data);
          if (titleText != null)
            titleText.append(data);
"""),
])
# The names of tags and attributes were found by reflection
F = 'javax/swing/text/html/HTML.java'
s = read(F)
for name, cl in (('tagMap', 'Tag'), ('attrMap', 'Attribute')):
    a = s.index('    if (%s == null)' % name)
    b = s.index('    return ', a)
    s = s[:a] + s[b:]
    s = s.replace('return %s.get(' % name, 'return (%s) %s.names.get(' % (cl, cl), 1) if ('return %s.get(' % name) in s \
        else re.sub(r'return \((\w+)\) ?%s\.get\(' % name, r'return (\1) \1.names.get(', s)
write(F, s)
patch(F, [
    ("""  public static final class Attribute
  {
""", """  public static final class Attribute
  {
    /** All of them, must be the first one here */
    static final java.util.HashMap names = new java.util.HashMap(160);

"""),
    ("""      name = a_name;
""", """      name = a_name;
      names.put(a_name, this);
"""),
    ("""  public static class Tag
  {
""", """  public static class Tag
  {
    /** All of them, must be the first one here */
    static final java.util.HashMap names = new java.util.HashMap(160);

"""),
    ("""      name = id;
      flags = 0;
""", """      name = id;
      flags = 0;
      if (getClass() == Tag.class)
        names.put(id, this);
"""),
    ("""      name = id;
      flags = a_flags;
""", """      name = id;
      flags = a_flags;
      if ((a_flags & SYNTHETIC) == 0 && getClass() == Tag.class)
        names.put(id, this);
"""),
])

# Fonts and their metrics, see HtmlFonts. The units "em" and "ex" were
# measured for each block, with a new font for each time.
patch('javax/swing/text/html/StyleSheet.java', [
    ("""    int realSize = getFontSize(a);
""", """    ViewAttributeSet va = a instanceof ViewAttributeSet ? (ViewAttributeSet) a
                                                        : null;
    if (va != null && va.font != null)
      return va.font;
    int realSize = getFontSize(a);
"""),
    ("""    return new Font(family, style, realSize);
""", """    Font f = de.jamiga.swing.HtmlFonts.get(family, style, realSize);
    if (va != null && va.complete())
      va.font = f;
    return f;
"""),
    ("""    FontRenderContext ctx = new FontRenderContext(null, false, false);
    Rectangle2D bounds = font.getStringBounds("M", ctx);
    return (float) bounds.getWidth();
""", """    return de.jamiga.swing.HtmlFonts.metrics(font).charWidth('M');
"""),
    ("""    FontRenderContext ctx = new FontRenderContext(null, false, false);
    Rectangle2D bounds = font.getStringBounds("x", ctx);
    return (float) bounds.getHeight();
""", """    return de.jamiga.swing.HtmlFonts.metrics(font).getAscent() * 2 / 3;
"""),
])
# What is inherited was looked for in all the views around, each time
patch('javax/swing/text/html/ViewAttributeSet.java', [
    ("""  private View view;
""", """  private View view;

  /** See StyleSheet.getFont() */
  java.awt.Font font;

  /** What came from the views around this one; not for the leaves */
  private java.util.HashMap inherited;

  /** Whether all the views around are there already */
  boolean complete()
  {
    return view.getContainer() != null;
  }
"""),
    ("""                AttributeSet resolveParent = getResolveParent();
                if (resolveParent != null)
                  val = resolveParent.getAttribute(cssKey);
""", """                if (inherited != null)
                  {
                    val = inherited.get(key);
                    if (val != null)
                      return val == NONE ? null : val;
                  }
                AttributeSet resolveParent = getResolveParent();
                if (resolveParent != null)
                  {
                    val = resolveParent.getAttribute(cssKey);
                    if (view.getViewCount() > 0 || inherited != null)
                      {
                        if (inherited == null)
                          inherited = new java.util.HashMap();
                        inherited.put(key, val == null ? NONE : val);
                      }
                  }
"""),
    ("""  private StyleSheet styleSheet;
""", """  private StyleSheet styleSheet;

  private static final Object NONE = new Object();
"""),
])
patch('javax/swing/text/GlyphView.java', [
    ("""      if (fontMetrics == null || ! font.equals(fontMetrics.getFont()))
        {
          Container c = v.getContainer();
          FontMetrics fm;
          if (c != null)
            fm = c.getFontMetrics(font);
          else
            fm = Toolkit.getDefaultToolkit().getFontMetrics(font);
          fontMetrics = fm;
        }
""", """      if (font != last)
        {
          fontMetrics = de.jamiga.swing.HtmlFonts.metrics(font);
          last = font;
        }
"""),
    ("""    FontMetrics fontMetrics;
""", """    FontMetrics fontMetrics;
    private Font last;
"""),
    ("                                  getContainer().getFontMetrics(getFont()));", "                                  de.jamiga.swing.HtmlFonts.metrics(getFont()));"),
    ("""        int end = glyphPainter.getBoundedPosition(this, start, pos, len);
""", """        int end = len >= Integer.MAX_VALUE ? getEndOffset()
          : glyphPainter.getBoundedPosition(this, start, pos, len);
"""),
    ("""  /** Returns the width of the longest word */
""", """  /** Is there a place to break the line? */
  boolean hasSpace()
  {
    Segment s = getText(getStartOffset(), getEndOffset());
    for (int i = s.offset + s.count - 1; i >= s.offset; i--)
      if (s.array[i] <= ' ')
        return true;
    return false;
  }

  /**
   * Is it nothing but text? Not <br> and <hr>, which always end the line.
   */
  boolean isText()
  {
    String n = getElement().getName();
    return ! "br".equals(n) && ! "hr".equals(n);
  }

  /** Returns the width of the longest word */
"""),
])
# The text was measured to find out whether a line must end behind it
patch('javax/swing/text/FlowView.java', [
    ("""          int breakWeight = view.getBreakWeight(axis, pos, span);
          if (breakWeight >= ForcedBreakWeight)
""", """          int breakWeight = view instanceof GlyphView
                            && ((GlyphView) view).isText() ? GoodBreakWeight
                            : view.getBreakWeight(axis, pos, span);
          if (breakWeight >= ForcedBreakWeight)
"""),
    ("""          if (v.getBreakWeight(axis, 0, Integer.MAX_VALUE)
              >= ForcedBreakWeight)
""", """          if (! (v instanceof GlyphView && ((GlyphView) v).isText())
              && v.getBreakWeight(axis, 0, Integer.MAX_VALUE)
                 >= ForcedBreakWeight)
"""),
    ("""          if (v.getBreakWeight(axis, 0, Integer.MAX_VALUE)
              == BadBreakWeight)
""", """          boolean text = axis == X_AXIS && v instanceof GlyphView
                         && ((GlyphView) v).isText();
          if (text && ! ((GlyphView) v).hasSpace()
              || v.getBreakWeight(axis, 0, Integer.MAX_VALUE) == BadBreakWeight)
"""),
])
patch('gnu/javax/swing/text/html/css/Selector.java', [
    ("""    boolean match = false;
    int numTags = tags.length;
""", """    if (elements[0].length() > 0 && tags.length > 0
        && ! elements[0].equals(tags[0]) && ! elements[0].equals("*"))
      return false;
    boolean match = false;
    int numTags = tags.length;
"""),
])
# default.css was read byte by byte through three streams
patch('javax/swing/text/html/HTMLEditorKit.java', [
    ('            InputStreamReader r = new InputStreamReader(in);\n', '            java.io.Reader r = new java.io.BufferedReader(new InputStreamReader(in));\n'),
    # The pane still shows the page before while the next one is read, so
    # pictures and style sheets were looked for there
    ("""        if (editorPane != null)
          hd.setBase(editorPane.getPage());
""", """        Object page = hd.getProperty(Document.StreamDescriptionProperty);
        if (page instanceof URL)
          hd.setBase((URL) page);
        else if (editorPane != null)
          hd.setBase(editorPane.getPage());
"""),
])
F = 'resource/javax/swing/text/html/default.css'
s = re.sub(r'/\*.*?\*/', '', read(F), flags=re.S)
write(F, re.sub(r'\s*([{};:])\s*', r'\1', re.sub(r'\s+', ' ', s)).strip() + '\n')
