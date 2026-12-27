import java.awt.*;
import java.awt.event.*;
import java.util.Vector;

/**
 * Tests the events of Java 1.0 (keyDown(), action(), handleEvent() ...) in a
 * program without listeners, and that components with listeners do not get
 * them. Prints the same as with the JDK, but needs a screen.
 *
 *   java -cp test/ OldEventTest
 */
public class OldEventTest extends Frame
{
  static int errors;
  static final Vector log = new Vector();

  /** Like the text window of ZPlet */
  static class Pad extends Canvas
  {
    public Dimension preferredSize()
    {
      return new Dimension(80, 40);
    }

    public boolean keyDown(Event e, int key)
    {
      log.addElement("down " + key + (e.id == Event.KEY_ACTION ? " action" : ""));
      return key != 'p';
    }

    public boolean mouseDown(Event e, int x, int y)
    {
      log.addElement("mouse " + x + "," + y + " x" + e.clickCount + (e.metaDown() ? " right" : ""));
      return x < 20;
    }

    public boolean mouseEnter(Event e, int x, int y)
    {
      log.addElement("enter");
      return true;
    }

    public boolean gotFocus(Event e, Object what)
    {
      log.addElement("focus");
      return true;
    }
  }

  public boolean keyDown(Event e, int key)
  {
    log.addElement("frame key " + key + " " + (e.target instanceof Pad));
    return true;
  }

  public boolean mouseDown(Event e, int x, int y)
  {
    log.addElement("frame mouse " + (x - pad.location().x) + "," + (y - pad.location().y));
    return true;
  }

  public boolean action(Event e, Object what)
  {
    log.addElement("action " + e.target.getClass().getName() + " " + what);
    return true;
  }

  public boolean handleEvent(Event e)
  {
    if (e.id == Event.WINDOW_DESTROY)
      log.addElement("destroy");
    else if (e.id == Event.LIST_SELECT)
      log.addElement("select " + e.arg);
    else if (e.id == Event.SCROLL_LINE_DOWN)
      log.addElement("scroll " + e.arg);
    return super.handleEvent(e);
  }

  static Pad pad;

  static void check(String name, AWTEvent e, String expected) throws Exception
  {
    // What is still in the queue belongs to an earlier step
    EventQueue q = Toolkit.getDefaultToolkit().getSystemEventQueue();
    Runnable nothing = new Runnable() { public void run() {} };
    q.invokeAndWait(nothing);
    log.removeAllElements();
    q.postEvent(e);
    q.invokeAndWait(nothing);
    q.invokeAndWait(nothing);
    String got = log.toString();
    boolean ok = got.equals(expected);
    if (! ok)
      errors++;
    System.out.println((ok ? "ok   " : "FAIL ") + name + ": " + got + (ok ? "" : " expected " + expected));
  }

  static KeyEvent key(Component c, int id, int mods, int code, char ch)
  {
    return new KeyEvent(c, id, 1000, mods, code, ch);
  }

  static MouseEvent mouse(Component c, int id, int mods, int x, int clicks)
  {
    return new MouseEvent(c, id, 1000, mods, x, 7, clicks, false);
  }

  public static void main(String[] args) throws Exception
  {
    OldEventTest f = new OldEventTest();
    f.setTitle("OldEventTest");
    f.setLayout(new FlowLayout());
    pad = new Pad();
    Button button = new Button("Los");
    Checkbox box = new Checkbox("An");
    Choice choice = new Choice();
    choice.addItem("eins");
    choice.addItem("zwei");
    List list = new List();
    list.addItem("oben");
    Scrollbar bar = new Scrollbar();
    f.add(pad);
    f.add(button);
    f.add(box);
    f.add(choice);
    f.add(list);
    f.add(bar);
    Menu menu = new Menu("Datei");
    MenuItem item = new MenuItem("Ende");
    menu.add(item);
    MenuBar menus = new MenuBar();
    menus.add(menu);
    f.setMenuBar(menus);
    f.pack();
    f.show();
    Thread.sleep(1000);

    check("focus", new FocusEvent(pad, FocusEvent.FOCUS_GAINED), "[focus]");
    check("small letter", key(pad, KeyEvent.KEY_PRESSED, 0, KeyEvent.VK_A, 'a'), "[down 97]");
    check("capital letter", key(pad, KeyEvent.KEY_PRESSED, InputEvent.SHIFT_MASK, KeyEvent.VK_A, 'A'), "[down 65]");
    check("return", key(pad, KeyEvent.KEY_PRESSED, 0, KeyEvent.VK_ENTER, '\n'), "[down 10]");
    check("cursor", key(pad, KeyEvent.KEY_PRESSED, 0, KeyEvent.VK_UP, KeyEvent.CHAR_UNDEFINED), "[down 1004 action]");
    check("function key", key(pad, KeyEvent.KEY_PRESSED, 0, KeyEvent.VK_F3, KeyEvent.CHAR_UNDEFINED), "[down 1010 action]");
    check("typed", key(pad, KeyEvent.KEY_TYPED, 0, KeyEvent.VK_UNDEFINED, 'a'), "[]");
    check("key for the frame", key(pad, KeyEvent.KEY_PRESSED, 0, KeyEvent.VK_P, 'p'), "[down 112, frame key 112 true]");
    check("mouse", mouse(pad, MouseEvent.MOUSE_PRESSED, InputEvent.BUTTON1_MASK, 5, 2), "[mouse 5,7 x2]");
    check("right button", mouse(pad, MouseEvent.MOUSE_PRESSED, InputEvent.BUTTON3_MASK, 5, 1), "[mouse 5,7 x1 right]");
    check("mouse for the frame", mouse(pad, MouseEvent.MOUSE_PRESSED, InputEvent.BUTTON1_MASK, 30, 1), "[mouse 30,7 x1, frame mouse 30,7]");
    check("enter", mouse(pad, MouseEvent.MOUSE_ENTERED, 0, 5, 0), "[enter]");
    check("button", new ActionEvent(button, ActionEvent.ACTION_PERFORMED, "Los"), "[action java.awt.Button Los]");
    check("checkbox", new ItemEvent(box, ItemEvent.ITEM_STATE_CHANGED, "An", ItemEvent.SELECTED), "[action java.awt.Checkbox true]");
    check("choice", new ItemEvent(choice, ItemEvent.ITEM_STATE_CHANGED, "zwei", ItemEvent.SELECTED), "[action java.awt.Choice zwei]");
    check("list", new ItemEvent(list, ItemEvent.ITEM_STATE_CHANGED, new Integer(0), ItemEvent.SELECTED), "[select 0]");
    check("scrollbar", new AdjustmentEvent(bar, AdjustmentEvent.ADJUSTMENT_VALUE_CHANGED, AdjustmentEvent.UNIT_INCREMENT, 3), "[scroll 3]");
    check("menu", new ActionEvent(item, ActionEvent.ACTION_PERFORMED, "Ende"), "[action java.awt.MenuItem Ende]");
    check("close", new WindowEvent(f, WindowEvent.WINDOW_CLOSING), "[destroy]");

    ActionListener listener = new ActionListener()
    {
      public void actionPerformed(ActionEvent e)
      {
        log.addElement("listener " + e.getActionCommand());
      }
    };
    button.addActionListener(listener);
    check("button with listener", new ActionEvent(button, ActionEvent.ACTION_PERFORMED, "Los"), "[listener Los]");
    menu.addActionListener(listener);
    check("menu with listener", new ActionEvent(item, ActionEvent.ACTION_PERFORMED, "Ende"), "[listener Ende]");

    System.out.println(errors == 0 ? "ALL OK" : errors + " ERRORS");
    System.exit(0);
  }
}
