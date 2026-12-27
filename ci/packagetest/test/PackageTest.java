package test;

import java.io.File;
import java.util.Enumeration;
import java.util.Properties;

/**
 * Tests java.lang.Package with the manifest of the JAR it comes in,
 * java.class.path and overridden methods of Properties. Must print the
 * same as with the JDK.
 *
 *   jar cfm packagetest.jar manifest.txt test part
 *   java -jar packagetest.jar
 */
public class PackageTest
{
  /** As in the telnet program JTA */
  static class Sections extends Properties
  {
    public String getProperty(String section, String key)
    {
      String value = getProperty(section + "." + key);
      return value != null ? value : getProperty(key);
    }
  }

  static void show(String title, Package p)
  {
    System.out.println(title + ": " + p);
    if (p == null)
      return;
    System.out.println("  " + p.getName() + ", " + p.getSpecificationTitle() + ", " + p.getSpecificationVendor()
                       + ", " + p.getSpecificationVersion());
    System.out.println("  " + p.getImplementationTitle() + ", " + p.getImplementationVendor()
                       + ", " + p.getImplementationVersion() + ", " + p.isSealed());
  }

  public static void main(String[] args) throws Exception
  {
    System.out.println("java.class.path: " + System.getProperty("java.class.path"));

    show("own", PackageTest.class.getPackage());
    show("part", new part.Part().getClass().getPackage());
    show("part by name", Package.getPackage("part"));
    show("none", Package.getPackage("no.such.name"));
    System.out.println("same: " + (Package.getPackage("part") == part.Part.class.getPackage()));
    show("array", new part.Part[0].getClass().getPackage());
    show("int", int.class.getPackage());
    Package p = Package.getPackage("part");
    System.out.println(p.isCompatibleWith("5.2") + " " + p.isCompatibleWith("5.3") + " " + p.isCompatibleWith("5.10"));
    System.out.println(p.isSealed(new File(System.getProperty("java.class.path")).toURL()));
    try
      {
        System.out.println(PackageTest.class.getPackage().isCompatibleWith("1"));
      }
    catch (NumberFormatException e)
      {
        System.out.println("NumberFormatException");
      }
    System.out.println("java.util: " + String.class.getPackage().getName() + ", "
                       + Package.getPackage("java.util").getSpecificationTitle());
    Package[] all = Package.getPackages();
    int found = 0;
    for (int i = 0; i < all.length; i++)
      {
        String name = all[i].getName();
        if (name.equals("part") || name.equals("test") || name.equals("java.lang"))
          found++;
      }
    System.out.println("in the list: " + found);

    // Each resource only once
    int count = 0;
    for (Enumeration e = ClassLoader.getSystemClassLoader().getResources("part/Part.class"); e.hasMoreElements(); e.nextElement())
      count++;
    System.out.println("resources: " + count);

    Properties s = new Sections();
    s.setProperty("host", "amiga");
    s.setProperty("Socket.port", "23");
    System.out.println(s.getProperty("Socket", "port") + " " + s.getProperty("Socket", "host")
                       + " " + s.getProperty("Socket", "none") + " " + s.getProperty("none"));
    Properties d = new Properties(s);
    System.out.println(d.getProperty("host") + " " + d.getProperty("none", "default"));
  }
}
