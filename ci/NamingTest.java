/*
 * Tests javax.naming without a server: names, attributes, references, the
 * search for factories. Must print the same as with the JDK.
 *
 *   NamingTest [<number of random names>]
 */

import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.ObjectInputStream;
import java.io.ObjectOutputStream;
import java.util.Enumeration;
import java.util.Hashtable;
import java.util.Properties;
import javax.naming.*;
import javax.naming.directory.*;
import javax.naming.spi.*;

public class NamingTest
{
  private static int seed = 4711;

  private static int random(int n)
  {
    seed = seed * 1103515245 + 12345;
    return (seed >>> 16) % n;
  }

  private static String text(String chars, int most)
  {
    StringBuffer b = new StringBuffer();
    for (int n = random(most + 1); n > 0; n--)
      b.append(chars.charAt(random(chars.length())));
    return b.toString();
  }

  private static String all(Name n)
  {
    StringBuffer b = new StringBuffer().append(n.size()).append(n.isEmpty() ? " empty" : "");
    for (Enumeration e = n.getAll(); e.hasMoreElements();)
      b.append(" [").append(e.nextElement()).append(']');
    return b.append(" -> ").append(n).append(" #").append(n.hashCode()).toString();
  }

  private static String problem(Throwable t)
  {
    // (the texts are not the same)
    return t instanceof NamingException && ! (t instanceof InvalidNameException) ? t.toString() : t.getClass().getName();
  }

  private static Name name(String s, Properties p) throws NamingException
  {
    return p == null ? (Name) new CompositeName(s) : new CompoundName(s, p);
  }

  /** Everything that a name can do */
  private static void check(String s, String t, Properties p)
  {
    System.out.print(s + " : ");
    try
      {
        Name a = name(s, p);
        System.out.println(all(a));
        Name b = name(t, p);
        int c = a.compareTo(b);
        System.out.println("  " + t + ": " + a.equals(b) + (c < 0 ? " <" : c > 0 ? " >" : " =") + " "
                           + a.startsWith(b) + " " + a.endsWith(b));
        if (a.size() > 1)
          System.out.println("  " + all(a.getPrefix(1)) + " | " + all(a.getSuffix(1)) + " "
                             + a.startsWith(a.getPrefix(1)) + a.endsWith(a.getSuffix(1)) + a.endsWith(a.getPrefix(1)));
        Name d = (Name) a.clone();
        System.out.println("  " + all(d.addAll(b)));
        System.out.println("  " + all(d.add(0, t).add("x")) + " " + d.remove(d.size() - 1) + " " + all(a));
      }
    catch (Exception e)
      {
        System.out.println(problem(e));
      }
  }

  private static Properties syntax(String direction, String more)
  {
    Properties p = new Properties();
    p.setProperty("jndi.syntax.direction", direction);
    for (java.util.StringTokenizer t = new java.util.StringTokenizer(more); t.hasMoreTokens();)
      {
        String s = t.nextToken();
        p.setProperty("jndi.syntax." + s.substring(0, s.indexOf('=')), s.substring(s.indexOf('=') + 1));
      }
    return p;
  }

  private static void names(int count)
  {
    System.out.println("--- names");
    String[] some = { "", "/", "//", "a", "a/", "/a", "a//b", "a/b/c", "\"a/b\"/c", "'a'/b", "'a'b", "\"a", "a\\", "a\\/b",
                      "a\\b", "cn=a\\,b", "a'b", "\\'a", "\\\\", "''/x", "ldap://host/dc=x" };
    for (int i = 0; i < some.length; i++)
      check(some[i], some[(i + 7) % some.length], null);
    Properties[] p = {
      null,
      syntax("right_to_left", "separator=, escape=\\ beginquote=\" ignorecase=true trimblanks=true"),
      syntax("left_to_right", "separator=. separator2=; beginquote=[ endquote=] beginquote2=' escape=!"),
      syntax("flat", "ignorecase=true"),
      syntax("right_to_left", "separator=, separator.typeval== beginquote=\" escape=\\"),
      syntax("left_to_right", "separator=:: escape=%%")
    };
    String[] chars = { "ab/\\\"'", "aB,\\\" ", "ab.;[]'!", "aB.", "a=,\"\\", "a:%" };
    for (int i = 0; i < count; i++)
      {
        int k = random(p.length);
        check(text(chars[k], 7), text(chars[k], 3), p[k]);
      }
    try
      {
        new CompoundName("a", syntax("up", ""));
      }
    catch (Exception e)
      {
        System.out.println(problem(e));
      }
    try
      {
        new CompoundName("a", syntax("left_to_right", ""));
      }
    catch (Exception e)
      {
        System.out.println(problem(e));
      }
    try
      {
        new CompositeName("a/b").getPrefix(3);
      }
    catch (Exception e)
      {
        System.out.println(e instanceof IndexOutOfBoundsException);
      }
  }

  private static Object copy(Object o) throws Exception
  {
    ByteArrayOutputStream b = new ByteArrayOutputStream();
    ObjectOutputStream out = new ObjectOutputStream(b);
    out.writeObject(o);
    out.close();
    return new ObjectInputStream(new ByteArrayInputStream(b.toByteArray())).readObject();
  }

  private static void attributes() throws Exception
  {
    System.out.println("--- attributes");
    BasicAttribute a = new BasicAttribute("mail");
    System.out.println(a + " " + a.size());
    try
      {
        a.get();
      }
    catch (Exception e)
      {
        System.out.println(e);
      }
    System.out.println(a.add("x") + " " + a.add("y") + " " + a.add("x") + " " + a);
    a.add(1, "z");
    try
      {
        a.set(0, "y");
      }
    catch (Exception e)
      {
        System.out.println(e);
      }
    System.out.println(a.set(0, "w") + " " + a + " " + a.contains("z") + a.remove("z") + a.remove("z") + " " + a.remove(0) + " " + a);
    BasicAttribute b = new BasicAttribute("b", new byte[] { 1, 2 });
    System.out.println(b.contains(new byte[] { 1, 2 }) + " " + b.contains(new byte[] { 1 }) + " " + b.hashCode() + " "
                       + b.equals(new BasicAttribute("b", new byte[] { 1, 2 })) + b.equals(new BasicAttribute("B", new byte[] { 1, 2 })));
    BasicAttribute c = new BasicAttribute("c", "1", true), d = new BasicAttribute("c", "2", true);
    c.add("2");
    c.add("2");
    d.add("1");
    d.add("2");
    System.out.println(c + " " + c.equals(d) + c.isOrdered() + c.equals(c.clone()) + " " + c.hashCode());
    a.add("k");
    d = new BasicAttribute("mail", "k");
    d.add("y");
    System.out.println(a.equals(d) + " " + (a.hashCode() == d.hashCode()) + " " + copy(a) + " " + copy(a).equals(a));

    BasicAttributes s = new BasicAttributes(true);
    System.out.println(s + " " + s.put(a) + " " + s.put("MAIL", "new") + " " + s + " " + s.get("Mail") + " " + s.size());
    System.out.println(s.equals(new BasicAttributes("MAIL", "new", true)) + " " + s.equals(new BasicAttributes("MAIL", "new"))
                       + " " + s.hashCode() + " " + copy(s) + " " + s.clone().equals(s) + " " + s.getIDs().next());
    s = new BasicAttributes("a", "1");
    System.out.println(s.get("A") + " " + s.remove("a") + " " + s.isCaseIgnored() + s.getAll().hasMore());
    try
      {
        a.getAttributeDefinition();
      }
    catch (NamingException e)
      {
        System.out.println(e);
      }
    System.out.println(new ModificationItem(DirContext.REPLACE_ATTRIBUTE, a));
  }

  private static void objects() throws Exception
  {
    System.out.println("--- references and results");
    Reference r = new Reference("a.B", new StringRefAddr("user", "id"), "a.Factory", null);
    r.add(new BinaryRefAddr("bytes", new byte[] { 1, -1, 16 }));
    System.out.print(r);
    System.out.println(r.get("user").getContent() + " " + r.equals(r.clone()) + r.equals(copy(r)) + " " + r.hashCode() + " " + r.size());
    System.out.println(new LinkRef("a/b").getLinkName() + " " + new LinkRef("a").getClassName());
    System.out.println(new NameClassPair("n", "c") + " " + new NameClassPair("n", "c", false) + " " + new Binding("n", "o") + " "
                       + new Binding("n", null) + " " + new SearchResult("n", null, new BasicAttributes()));
    NamingException e = new NameNotFoundException("text");
    e.setRemainingName(new CompositeName("a/b"));
    e.appendRemainingComponent("c/d");
    e.setRootCause(new java.io.IOException("root"));
    e.setResolvedObj("obj");
    System.out.println(e + " | " + e.toString(true) + " | " + e.getCause() + " " + e.getExplanation());
    e = new NamingException();
    e.appendRemainingName(new CompositeName("x"));
    e.appendRemainingName(new CompositeName("y"));
    System.out.println(e + " " + e.getRootCause() + " " + e.getResolvedName());
    AttributeModificationException m = new AttributeModificationException("m");
    System.out.println(m);
  }

  // --- factories ---

  public static final class Start implements InitialContextFactory
  {
    public Context getInitialContext(Hashtable env)
    {
      System.out.println("start " + env.get(Context.PROVIDER_URL) + " " + env.get("own"));
      return null;
    }
  }

  public static final class Maker implements ObjectFactory
  {
    public Object getObjectInstance(Object info, Name name, Context ctx, Hashtable env)
    {
      return info instanceof Reference ? "made from " + ((Reference) info).get("user").getContent() : info.equals("no") ? null : "listed " + info;
    }
  }

  private static void factories() throws Exception
  {
    System.out.println("--- factories");
    Hashtable env = new Hashtable();
    try
      {
        new InitialContext().lookup("x");
      }
    catch (NamingException e)
      {
        System.out.println(e);
      }
    env.put(Context.INITIAL_CONTEXT_FACTORY, "not.There");
    try
      {
        new InitialContext(env);
      }
    catch (NamingException e)
      {
        System.out.println(e.getMessage() + " " + (e.getRootCause() instanceof ClassNotFoundException));
      }
    env.put(Context.INITIAL_CONTEXT_FACTORY, "NamingTest$Start");
    env.put("own", "value");
    System.setProperty(Context.PROVIDER_URL, "system:");
    try
      {
        new InitialContext(env);
      }
    catch (NamingException e)
      {
        System.out.println(e);
      }
    System.out.println(env.size());
    System.getProperties().remove(Context.PROVIDER_URL);
    env.clear();
    Reference r = new Reference("a.B", new StringRefAddr("user", "id"), "NamingTest$Maker", null);
    System.out.println(NamingManager.getObjectInstance(r, null, null, env));
    env.put(Context.OBJECT_FACTORIES, "not.There:NamingTest$Maker");
    System.out.println(NamingManager.getObjectInstance("yes", null, null, env) + " "
                       + DirectoryManager.getObjectInstance("no", null, null, env, null));
    System.out.println(NamingManager.getStateToBind("state", null, null, env) + " " + NamingManager.getURLContext("nothing", env));
    r = new Reference("a.B", "not.There", null);
    System.out.println(NamingManager.getObjectInstance(r, null, null, new Hashtable()) == r);
  }

  public static void main(String[] args) throws Exception
  {
    names(args.length > 0 ? Integer.parseInt(args[0]) : 40);
    attributes();
    objects();
    factories();
    System.out.println("--- end");
  }
}
