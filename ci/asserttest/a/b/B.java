package asserttest.a.b;

/** For ci/AssertTest.java */
public class B
{
  public static String check()
  {
    boolean on = false;
    assert on = true;
    return on ? "on" : "off";
  }
}
