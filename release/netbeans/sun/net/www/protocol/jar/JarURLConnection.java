package sun.net.www.protocol.jar;
/**
 * NetBeans 3.5.1 looks into these two classes of Sun's JDK to work around a
 * bug there (4646668: the JDK never closes some JAR files) and prints an
 * exception when they are missing.
 */
public class JarURLConnection {
    private static JarFileFactory factory = new JarFileFactory();
}
