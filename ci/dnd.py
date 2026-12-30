#!/usr/bin/env python3
"""Drag and drop: java.awt.dnd, java.awt.datatransfer and Swing's support.

Usage: ci/dnd.py <Classpath 0.12> <Classpath 0.92> <classpath/>

Classpath only has the names of most classes. The own ones in classpath/ take
their places here, those that only carry values come from 0.92. The rest are
corrections, after those of swing.py. See docs/BUILDING.md.
"""
import glob, os, shutil, sys

CP, NEW, OWN = sys.argv[1:4]

def patch(name, reps):
    p = CP + '/' + name
    s = open(p, encoding='latin-1').read()
    for old, new in reps:
        assert s.count(old) == 1, (name, s.count(old), old)
        s = s.replace(old, new)
    open(p, 'w', encoding='latin-1').write(s)

for name in ('DnDEventMulticaster', 'DragGestureEvent', 'DragSourceDragEvent', 'DragSourceDropEvent', 'DragSourceEvent',
             'DropTargetEvent', 'MouseDragGestureRecognizer'):
    shutil.copy('%s/java/awt/dnd/%s.java' % (NEW, name), CP + '/java/awt/dnd/')
for d in ('java/awt/dnd', 'java/awt/datatransfer', 'javax/swing'):
    for f in glob.glob('%s/%s/*.java' % (OWN, d)):
        shutil.copy(f, '%s/%s/' % (CP, d))

# (what the target would do, whatever the user has chosen)
patch('java/awt/dnd/DragSourceDragEvent.java', [('''    return (dropAction
            & targetActions
''', '''    return (targetActions
''')])

patch('java/awt/Component.java', [
('''  public void setDropTarget(DropTarget dt)
  {
    this.dropTarget = dt;
  }
''', '''  public synchronized void setDropTarget(DropTarget dt)
  {
    DropTarget old = dropTarget;
    if (dt == old)
      return;
    if (old != null)
      {
        old.removeNotify(peer);
        dropTarget = null;
        old.setComponent(null);
      }
    dropTarget = dt;
    if (dt != null)
      {
        dt.setComponent(this);
        dt.addNotify(peer);
        ((gnu.java.awt.ClasspathToolkit) Toolkit.getDefaultToolkit()).dropsUsed(dt);
      }
  }
''')])

# (the toolkit makes the pointers when somebody asks for them)
patch('java/awt/Toolkit.java', [('''    return desktopProperties.get(propertyName);
''', '''    Object value = desktopProperties.get(propertyName);
    if (value == null)
      {
        value = lazilyLoadDesktopProperty(propertyName);
        if (value != null)
          desktopProperties.put(propertyName, value);
      }
    return value;
''')])

# ---------- Swing

# Handlers and drop targets are made when somebody needs them
patch('javax/swing/JComponent.java', [
('''  public TransferHandler getTransferHandler()
  {
    return transferHandler;
  }
''', '''  public TransferHandler getTransferHandler()
  {
    if (transferHandler == null && ! transferHandlerSet)
      return de.jamiga.swing.Transfers.of(this);
    return transferHandler;
  }

  /** The program chose one, or none */
  private transient boolean transferHandlerSet, dropTargetSet;

  public synchronized void setDropTarget(DropTarget target)
  {
    dropTargetSet = true;
    super.setDropTarget(target);
  }

  public DropTarget getDropTarget()
  {
    DropTarget target = super.getDropTarget();
    if (target == null && ! dropTargetSet && getTransferHandler() != null
        && ! Boolean.getBoolean("suppressSwingDropSupport"))
      super.setDropTarget(target = new de.jamiga.swing.Drops());
    return target;
  }
'''),
('''    if (transferHandler == newHandler)
      return;
''', '''    if (transferHandler == newHandler && newHandler != null)
      return;
'''),
('''    TransferHandler oldHandler = transferHandler;
    transferHandler = newHandler;
''', '''    TransferHandler oldHandler = transferHandler;
    transferHandler = newHandler;
    transferHandlerSet = true;
    // (as after new, if the program did not set a target of its own)
    DropTarget target = super.getDropTarget();
    if (target == null || target instanceof javax.swing.plaf.UIResource)
      {
        super.setDropTarget(null);
        dropTargetSet = false;
      }
    if (newHandler != null)
      ((gnu.java.awt.ClasspathToolkit) java.awt.Toolkit.getDefaultToolkit()).dropsUsed(null);
''')])

# Cut, copy and paste of the texts are there, too
p = CP + '/javax/swing/text/JTextComponent.java'
s = open(p, encoding='latin-1').read()
a = s.index('  class DefaultTransferHandler extends TransferHandler\n')
b = s.index('  private static final long serialVersionUID = -8796518220218978795L;\n')
s = s[:a] + s[b:]
for old in ('  private static DefaultTransferHandler defaultTransferHandler;\n', '''    // Install default TransferHandler if none set.
    if (getTransferHandler() == null)
      {
        if (defaultTransferHandler == null)
          defaultTransferHandler = new DefaultTransferHandler();

        setTransferHandler(defaultTransferHandler);
      }

'''):
    assert s.count(old) == 1, old
    s = s.replace(old, '')
open(p, 'w', encoding='latin-1').write(s)
# (a text that has no size yet)
patch('javax/swing/text/JTextComponent.java', [
('        caret.setMagicCaretPosition(modelToView(dot).getLocation());\n', '''        Rectangle place = modelToView(dot);
        if (place != null)
          caret.setMagicCaretPosition(place.getLocation());
''')])

# ----- the begin of a drag, after setDragEnabled(true). In all of them a
# press on something that is selected already changes nothing until the
# button is released.
patch('javax/swing/plaf/basic/BasicListUI.java', [
('''      // We need to explicitly request focus.
      list.requestFocusInWindow();
''', '''      // We need to explicitly request focus.
      list.requestFocusInWindow();
      int index;
      if (list.getDragEnabled()
          && (index = locationToIndex(list, event.getPoint())) != -1
          && de.jamiga.swing.DragGesture.pressed(list, event)
          && ! list.isSelectedIndex(index)
          && ! event.isShiftDown() && ! event.isControlDown())
        list.setSelectedIndex(index);
'''),
('''    public void mouseReleased(MouseEvent event)
    {
''', '''    public void mouseReleased(MouseEvent event)
    {
      if (list.getDragEnabled())
        de.jamiga.swing.DragGesture.released(list);
'''),
('''    public void mouseDragged(MouseEvent event)
    {
''', '''    public void mouseDragged(MouseEvent event)
    {
      if (list.getDragEnabled()
          && de.jamiga.swing.DragGesture.dragged(list, event))
        return;
''')])

# (only the last one was selected)
patch('javax/swing/JList.java', [('''    for (int i = 0; i < a.length; ++i)
      setSelectedIndex(a[i]);
''', '''    selectionModel.setValueIsAdjusting(true);
    clearSelection();
    int size = getModel().getSize();
    for (int i = 0; i < a.length; ++i)
      if (a[i] < size)
        addSelectionInterval(a[i], a[i]);
    selectionModel.setValueIsAdjusting(false);
''')])

# (only one node could be selected, and the root of an array was there)
reps = [('''    setSelectionModel(new EmptySelectionModel());
    selectionModel.setSelectionMode(TreeSelectionModel.SINGLE_TREE_SELECTION);
''', '''    setSelectionModel(new DefaultTreeSelectionModel());
''')]
for kind in ('Hashtable', 'Object[]', 'Vector'):
    reps.append(('''  public JTree(%s value)
  {
    this(createTreeModel(value));
''' % kind, '''  public JTree(%s value)
  {
    this(createTreeModel(value));
    setRootVisible(false);
    setShowsRootHandles(true);
''' % kind))
reps.append(('new DynamicUtilTreeNode(value, value)', 'new DynamicUtilTreeNode("root", value)'))
patch('javax/swing/JTree.java', reps)

# (mostly only rows can be selected)
patch('javax/swing/JTable.java', [('''    return isRowSelected(row) && isColumnSelected(column);
''', '''    boolean rows = getRowSelectionAllowed();
    boolean columns = getColumnSelectionAllowed();
    return (rows || columns) && (! rows || isRowSelected(row))
           && (! columns || isColumnSelected(column));
'''),
('    this.dragEnabled = true;\n', '    this.dragEnabled = false;\n')])
patch('javax/swing/plaf/basic/BasicTableUI.java', [
('''    public void mousePressed(MouseEvent e) 
    {
      if (table.isEnabled())
        {
''', '''    /** The press on a selected cell, null: there was none */
    private MouseEvent later;

    public void mousePressed(MouseEvent e) 
    {
      later = null;
      if (table.isEnabled() && table.getDragEnabled())
        {
          int row = table.rowAtPoint(e.getPoint());
          int column = table.columnAtPoint(e.getPoint());
          if (row != -1 && column != -1
              && de.jamiga.swing.DragGesture.pressed(table, e)
              && ! e.isShiftDown() && table.isCellSelected(row, column))
            {
              later = e;
              return;
            }
        }
      select(e);
    }

    private void select(MouseEvent e)
    {
      if (table.isEnabled())
        {
'''),
('''    public void mouseReleased(MouseEvent e) 
    {
''', '''    public void mouseReleased(MouseEvent e) 
    {
      if (table.getDragEnabled())
        de.jamiga.swing.DragGesture.released(table);
      if (later != null)
        select(later);
      later = null;
'''),
('''    public void mouseDragged(MouseEvent e) 
    {
''', '''    public void mouseDragged(MouseEvent e) 
    {
      if (table.getDragEnabled()
          && de.jamiga.swing.DragGesture.dragged(table, e))
        return;
''')])

p = CP + '/javax/swing/plaf/basic/BasicTreeUI.java'
s = open(p, encoding='latin-1').read()
a = s.index('  public class MouseHandler\n')
b = s.index('  public class MouseInputHandler\n', a)
k = s[a:b]
for old, new in (('''    public void mousePressed(MouseEvent e)
    {
''', '''    public void mousePressed(MouseEvent e)
    {
      later = null;
      if (tree != null && tree.isEnabled() && tree.getDragEnabled())
        {
          TreePath path = getClosestPathForLocation(tree, e.getX(), e.getY());
          Rectangle bounds = path == null ? null : getPathBounds(tree, path);
          if (bounds != null && bounds.contains(e.getX(), e.getY())
              && de.jamiga.swing.DragGesture.pressed(tree, e))
            {
              // (it does not listen all the time)
              tree.removeMouseMotionListener(this);
              tree.addMouseMotionListener(this);
              if (tree.isPathSelected(path) && e.getClickCount() == 1
                  && ! e.isShiftDown())
                {
                  later = e;
                  return;
                }
            }
        }
      press(e);
    }

    /** The press on a selected node, null: there was none */
    private MouseEvent later;

    private void press(MouseEvent e)
    {
'''),
('''    public void mouseDragged(MouseEvent e)
    throws NotImplementedException
    {
''', '''    public void mouseDragged(MouseEvent e)
    {
      de.jamiga.swing.DragGesture.dragged(tree, e);
'''),
('''    public void mouseReleased(MouseEvent e)
    throws NotImplementedException
    {
''', '''    public void mouseReleased(MouseEvent e)
    {
      if (tree == null || ! tree.getDragEnabled())
        return;
      tree.removeMouseMotionListener(this);
      de.jamiga.swing.DragGesture.released(tree);
      if (later != null)
        press(later);
      later = null;
''')):
    assert k.count(old) == 1, old
    k = k.replace(old, new)
open(p, 'w', encoding='latin-1').write(s[:a] + k + s[b:])

patch('javax/swing/text/DefaultCaret.java', [
('''  public void mouseDragged(MouseEvent event)
  {
''', '''  public void mouseDragged(MouseEvent event)
  {
    if (textComponent.getDragEnabled()
        && de.jamiga.swing.DragGesture.dragged(textComponent, event))
      return;
'''),
('''  public void mousePressed(MouseEvent event)
  {
    
''', '''  public void mousePressed(MouseEvent event)
  {
    later = null;
    if (textComponent.getDragEnabled() && getDot() != getMark()
        && ! event.isShiftDown())
      {
        int pos = textComponent.viewToModel(event.getPoint());
        if (pos >= Math.min(getDot(), getMark())
            && pos < Math.max(getDot(), getMark())
            && de.jamiga.swing.DragGesture.pressed(textComponent, event))
          {
            later = event;
            return;
          }
      }
    press(event);
  }

  /** The press on the selected text, null: there was none */
  private transient MouseEvent later;

  private void press(MouseEvent event)
  {
'''),
('''  public void mouseReleased(MouseEvent event)
  {
''', '''  public void mouseReleased(MouseEvent event)
  {
    if (later == null)
      return;
    de.jamiga.swing.DragGesture.released(textComponent);
    press(later);
    later = null;
''')])

patch('javax/swing/JFileChooser.java', [('''    dragEnabled = b;
''', '''    if (b || dragEnabled)
      de.jamiga.swing.Transfers.files(this, b);
    dragEnabled = b;
''')])
patch('javax/swing/plaf/metal/MetalFileChooserUI.java', [('''    tableClickList = new TableClickListener(fileTable, fc);
''', '''    if (fc.getDragEnabled())
      {
        fileTable.setTransferHandler(fileList.getTransferHandler());
        fileTable.setDragEnabled(true);
      }
    tableClickList = new TableClickListener(fileTable, fc);
'''),
# (the list is made when the dialog is shown)
('''    fileListPanel.setPreferredSize(new Dimension(405, 135));
''', '''    fileListPanel.setPreferredSize(new Dimension(405, 135));
    if (fc.getDragEnabled())
      de.jamiga.swing.Transfers.files(fileListPanel, true);
''')])

# ----- listeners of the caret (what was dropped moves it) were never told, and
# a change of the text behind it moved it, too
patch('javax/swing/text/DefaultCaret.java', [
('''          int dot = getDot();
          setDot(dot + event.getLength());
''', '''          int offset = event.getOffset(), length = event.getLength();
          int dot = getDot(), mark = getMark();
          place(dot >= offset ? dot + length : dot,
                mark >= offset ? mark + length : mark);
'''),
('''          int dot = getDot();
          setDot(dot - event.getLength());
''', '''          int offset = event.getOffset(), length = event.getLength();
          int dot = getDot(), mark = getMark();
          place(dot <= offset ? dot : Math.max(offset, dot - length),
                mark <= offset ? mark : Math.max(offset, mark - length));
'''),
('''    public void insertUpdate(DocumentEvent event)
    {
''', '''    private void place(int dot, int mark)
    {
      if (dot == getDot() && mark == getMark())
        return;
      setDot(mark);
      if (dot != mark)
        moveDot(dot);
    }

    public void insertUpdate(DocumentEvent event)
    {
'''),
('''        Document doc = textComponent.getDocument();
        if (doc != null)
          this.dot = Math.min(dot, doc.getLength());
        this.dot = Math.max(this.dot, 0);
        
        handleHighlight();
''', '''        int old = this.dot;
        Document doc = textComponent.getDocument();
        if (doc != null)
          this.dot = Math.min(dot, doc.getLength());
        this.dot = Math.max(this.dot, 0);
        
        handleHighlight();
        if (this.dot != old)
          fireStateChanged();
'''),
('''        Document doc = textComponent.getDocument();
        if (doc != null)
          this.dot = Math.min(dot, doc.getLength());
        this.dot = Math.max(this.dot, 0);
        this.mark = this.dot;
        
        clearHighlight();
''', '''        int oldDot = this.dot, oldMark = this.mark;
        Document doc = textComponent.getDocument();
        if (doc != null)
          this.dot = Math.min(dot, doc.getLength());
        this.dot = Math.max(this.dot, 0);
        this.mark = this.dot;
        
        clearHighlight();
        if (this.dot != oldDot || this.mark != oldMark)
          fireStateChanged();
''')])
patch('javax/swing/text/JTextComponent.java', [
('''    if (caret != null)
      caret.deinstall(this);
''', '''    if (caret != null)
      {
        caret.deinstall(this);
        caret.removeChangeListener(caretChange);
      }
'''),
('''    if (caret != null)
      caret.install(this);
''', '''    if (caret != null)
      {
        caret.install(this);
        if (caretChange == null)
          caretChange = new CaretChange(this);
        caret.addChangeListener(caretChange);
      }
'''),
('''  public void setCaret(Caret newCaret)
  {
''', '''  private transient CaretChange caretChange;

  /** Tells the CaretListeners what the caret tells */
  private static final class CaretChange extends CaretEvent
    implements javax.swing.event.ChangeListener
  {
    private int dot, mark;

    CaretChange(JTextComponent c)
    {
      super(c);
    }

    public int getDot()
    {
      return dot;
    }

    public int getMark()
    {
      return mark;
    }

    public void stateChanged(javax.swing.event.ChangeEvent e)
    {
      Caret caret = (Caret) e.getSource();
      dot = caret.getDot();
      mark = caret.getMark();
      ((JTextComponent) getSource()).fireCaretUpdate(this);
    }
  }

  public void setCaret(Caret newCaret)
  {
''')])

# A text keeps its selection when another one gets one: it is only not shown
# without the focus
patch('javax/swing/text/DefaultCaret.java', [
('                  c.setDot(c.getDot());\n', '                  c.setSelectionVisible(false);\n'),
('''  public void focusGained(FocusEvent event)
  {
''', '''  public void focusGained(FocusEvent event)
  {
    setSelectionVisible(true);
''')])
