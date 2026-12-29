package asserttest.a;

/** For ci/AssertTest.java */
public class A
{
  public static String check()
  {
    boolean on = false;
    assert on = true;
    return on ? "on" : "off";
  }
}
