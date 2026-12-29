/** Assertions (java -ea): must print the same as with the JDK for all options */
public class AssertTest
{
  static class Inner
  {
    static String check()
    {
      boolean on = false;
      assert on = true;
      return on ? "on" : "off";
    }
  }

  public static void main(String[] args) throws Exception
  {
    boolean on = false;
    assert on = true;
    System.out.println("main " + (on ? "on" : "off") + ", inner " + Inner.check()
                       + ", a " + asserttest.a.A.check() + ", a.b " + asserttest.a.b.B.check()
                       + ", system " + String.class.desiredAssertionStatus());
    try
      {
        assert ! on : "message " + 42;
        System.out.println("no error");
      }
    catch (AssertionError e)
      {
        System.out.println(e + " " + e.getStackTrace()[0]);
      }
    ClassLoader cl = AssertTest.class.getClassLoader();
    cl.setDefaultAssertionStatus(true);
    cl.setPackageAssertionStatus("asserttest.c", false);
    cl.setClassAssertionStatus("asserttest.c.D", true);
    System.out.println("c.C " + asserttest.c.C.check() + ", c.D " + asserttest.c.D.check());
  }
}
