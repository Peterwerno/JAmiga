package asserttest.c;

/** For ci/AssertTest.java */
public class C
{
  public static String check()
  {
    boolean on = false;
    assert on = true;
    return on ? "on" : "off";
  }
}
