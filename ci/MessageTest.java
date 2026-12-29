/*
 * The messages of ArithmeticException and NumberFormatException. Prints the
 * same with the JDK and with JAmiga.
 *
 * Author: Peter Werno <pwerno@gmx.de>
 */
public class MessageTest
{
  static int zero;
  static long longZero;

  static int idiv(int a, int b) { return a / b; }
  static int irem(int a, int b) { return a % b; }
  static long ldiv(long a, long b) { return a / b; }
  static long lrem(long a, long b) { return a % b; }

  static void divide(int what)
  {
    try
      {
        switch (what)
          {
          case 0: idiv(7, zero); break;
          case 1: irem(7, zero); break;
          case 2: ldiv(7, longZero); break;
          case 3: lrem(7, longZero); break;
          }
        System.out.println("no exception");
      }
    catch (ArithmeticException e)
      {
        System.out.println(what + " " + e);
      }
  }

  static void parse(int what, String s)
  {
    String result;
    try
      {
        switch (what)
          {
          case 0: result = "" + Integer.parseInt(s); break;
          case 1: result = "" + Long.parseLong(s); break;
          case 2: result = "" + Short.parseShort(s); break;
          case 3: result = "" + Byte.parseByte(s); break;
          case 4: result = "" + Integer.valueOf(s, 16); break;
          case 5: result = "" + new Integer(s); break;
          default: result = "" + Double.parseDouble(s); break;
          }
      }
    catch (NumberFormatException e)
      {
        result = e.toString();
      }
    catch (NullPointerException e)
      {
        result = "NullPointerException";
      }
    System.out.println(what + " " + s + ": " + result);
  }

  static void decode(int what, String s)
  {
    String result;
    try
      {
        switch (what)
          {
          case 0: result = "" + Integer.decode(s); break;
          case 1: result = "" + Long.decode(s); break;
          case 2: result = "" + Short.decode(s); break;
          default: result = "" + Byte.decode(s); break;
          }
      }
    catch (NumberFormatException e)
      {
        result = e.toString();
      }
    System.out.println("decode " + what + " " + s + ": " + result);
  }

  public static void main(String[] args)
  {
    // The first calls are interpreted, the later ones compiled
    for (int i = 0; i < 2000; i++)
      {
        idiv(i, 3); irem(i, 3); ldiv(i, 3); lrem(i, 3);
        if (i % 1000 == 0)
          for (int k = 0; k < 4; k++)
            divide(k);
      }
    for (int k = 0; k < 4; k++)
      divide(k);

    String[] texts = { "12", "-12", "zwoelf", "", " ", "-", "1x", "1.5", "300", "-129", "70000",
                       "2147483647", "2147483648", "-2147483648", "-2147483649",
                       "9223372036854775807", "9223372036854775808", null };
    for (int what = 0; what < 7; what++)
      for (int i = 0; i < texts.length; i++)
        // The JDK has a text of its own for an empty double
        if (what < 6 || texts[i] == null || texts[i].trim().length() > 0)
          parse(what, texts[i]);
    String[] codes = { "0x10", "010", "#f", "-0x80", "abc", "1x", "300", "70000", "-" };
    for (int what = 0; what < 4; what++)
      for (int i = 0; i < codes.length; i++)
        decode(what, codes[i]);
    System.out.println("DONE");
  }
}
