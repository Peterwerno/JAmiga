/*
 * Tests LDAP (de.jamiga.ldap) with the servers of ci/ldapserver.py. Must
 * print the same as with the JDK.
 *
 *   LdapTest [<name of a test> ...]     (none: all but tls)
 *
 * -Dhost= and -Dport= say where the servers are (localhost, 3890).
 */

import java.util.ArrayList;
import java.util.Collections;
import java.util.Hashtable;
import javax.naming.*;
import javax.naming.directory.*;
import javax.naming.ldap.*;

public class LdapTest
{
  private static final String BASE = "dc=jamiga,dc=test";
  private static final String[] ALL = {
    "login", "read", "search", "filters", "names", "limits", "change", "objects", "referrals", "urls", "controls",
    "schema", "errors", "parallel", "extended"
  };

  static String host = System.getProperty("host", "localhost");
  static int port = Integer.getInteger("port", 3890).intValue();

  static void print(Object o)
  {
    System.out.println(o);
  }

  static Hashtable env(boolean admin)
  {
    Hashtable e = new Hashtable();
    e.put(Context.INITIAL_CONTEXT_FACTORY, "com.sun.jndi.ldap.LdapCtxFactory");
    e.put(Context.PROVIDER_URL, "ldap://" + host + ":" + port + "/" + BASE);
    if (admin)
      {
        e.put(Context.SECURITY_AUTHENTICATION, "simple");
        e.put(Context.SECURITY_PRINCIPAL, "cn=admin," + BASE);
        e.put(Context.SECURITY_CREDENTIALS, "geheim");
      }
    return e;
  }

  static DirContext open(boolean admin) throws NamingException
  {
    return new InitialDirContext(env(admin));
  }

  static String text(Object v)
  {
    if (! (v instanceof byte[]))
      return String.valueOf(v);
    StringBuffer b = new StringBuffer("bytes");
    for (int i = 0; i < ((byte[]) v).length; i++)
      b.append(' ').append(((byte[]) v)[i]);
    return b.toString();
  }

  /** Always in the same order */
  static String text(Attributes a) throws NamingException
  {
    ArrayList all = new ArrayList();
    for (NamingEnumeration e = a.getAll(); e.hasMore();)
      {
        Attribute x = (Attribute) e.next();
        ArrayList values = new ArrayList();
        for (NamingEnumeration v = x.getAll(); v.hasMore();)
          values.add(text(v.next()));
        Collections.sort(values);
        all.add(x.getID() + "=" + values);
      }
    Collections.sort(all);
    return all.toString();
  }

  static String text(NamingException e)
  {
    // (the port is not always the same)
    String s = e.toString();
    if (e instanceof ReferralException)
      s = "ReferralException" + s.substring(s.indexOf(':'));
    int i;
    for (int p = port; p < port + 3; p++)
      while ((i = s.indexOf(":" + p)) >= 0)
        s = s.substring(0, i) + ":PORT" + (p - port) + s.substring(i + 5);
    return s;
  }

  static void list(NamingEnumeration e) throws NamingException
  {
    ArrayList all = new ArrayList();
    try
      {
        while (e.hasMore())
          {
            NameClassPair p = (NameClassPair) e.next();
            String s = p.getName() + (p.isRelative() ? "" : " (not relative)");
            if (p instanceof SearchResult)
              s += " " + text(((SearchResult) p).getAttributes());
            else if (! (p instanceof Binding))
              s += " " + p.getClassName();
            else if (((Binding) p).getObject() instanceof Context)
              s += " -> " + ((Context) ((Binding) p).getObject()).getNameInNamespace();
            else
              s += " -> " + ((Binding) p).getObject();
            all.add(s);
          }
      }
    catch (NamingException x)
      {
        all.add("~ " + text(x));
      }
    Collections.sort(all);
    for (int i = 0; i < all.size(); i++)
      print("  " + all.get(i));
  }

  // --- the tests ---

  static void login() throws Exception
  {
    String[] users = { "cn=admin," + BASE, "cn=admin," + BASE, "cn=Peter Test,ou=people," + BASE, "cn=nobody", "bad name" };
    String[] passwords = { "geheim", "wrong", "amiga", "x", "x" };
    for (int i = 0; i < users.length; i++)
      try
        {
          Hashtable e = env(false);
          e.put(Context.SECURITY_PRINCIPAL, users[i]);
          e.put(Context.SECURITY_CREDENTIALS, passwords[i]);
          new InitialDirContext(e).close();
          print(users[i] + ": ok");
        }
      catch (NamingException x)
        {
          print(users[i] + ": " + text(x));
        }
    Hashtable e = env(false);
    e.put(Context.SECURITY_AUTHENTICATION, "nothing");
    e.put(Context.SECURITY_PRINCIPAL, "x");
    e.put(Context.SECURITY_CREDENTIALS, "x");
    try
      {
        new InitialDirContext(e);
      }
    catch (AuthenticationNotSupportedException x)
      {
        print(x);
      }
    // The first server does not answer
    e = env(false);
    e.put(Context.PROVIDER_URL, "ldap://" + host + ":1/" + BASE + " ldap://" + host + ":" + port + "/" + BASE);
    DirContext c = new InitialDirContext(e);
    print(c.getAttributes("", new String[] { "o" }));
    c.close();
    e.put(Context.PROVIDER_URL, "ldap://" + host + ":1/");
    try
      {
        new InitialDirContext(e);
      }
    catch (CommunicationException x)
      {
        print(x.getMessage() + " " + (x.getRootCause() instanceof java.io.IOException));
      }
    // Another user on the same connection
    LdapContext l = new InitialLdapContext(env(false), null);
    print(text(l.getAttributes("cn=Peter Test,ou=people", new String[] { "userPassword", "cn" })));
    l.addToEnvironment(Context.SECURITY_PRINCIPAL, "cn=admin," + BASE);
    l.addToEnvironment(Context.SECURITY_CREDENTIALS, "geheim".getBytes());
    l.reconnect(null);
    print(text(l.getAttributes("cn=Peter Test,ou=people", new String[] { "userPassword", "cn" })));
    l.removeFromEnvironment(Context.SECURITY_PRINCIPAL);
    l.removeFromEnvironment(Context.SECURITY_CREDENTIALS);
    print(text(l.getAttributes("cn=Peter Test,ou=people", new String[] { "userPassword", "cn" })));
    l.close();
  }

  static void read() throws Exception
  {
    DirContext c = open(false);
    print(text(c.getAttributes("")));
    print(text(c.getAttributes("cn=Peter Test,ou=people")));
    print(text(c.getAttributes("cn=peter test, OU=people", new String[] { "MAIL", "sn", "nothing" })));
    print(text(c.getAttributes("ou=people", new String[0])));
    print(text(c.getAttributes("ou=people", new String[] { "entryDN", "hasSubordinates" })));
    print(c.getNameInNamespace());
    DirContext p = (DirContext) c.lookup("ou=people");
    print(p.getNameInNamespace() + " " + text(p.getAttributes("cn=Anna Beispiel")));
    print(p.composeName("cn=x", "ou=y"));
    c.close();
    // (it has the connection for itself now)
    print(text(p.getAttributes("cn=Anna Beispiel", new String[] { "sn" })));
    Attribute a = p.getAttributes("cn=Peter Test").get("jpegphoto");
    print(a.getID() + " " + text(a.get()));
    p.addToEnvironment("java.naming.ldap.attributes.binary", "sn mail");
    print(text(p.getAttributes("cn=Anna Beispiel", new String[] { "sn", "mail" })));
    p.addToEnvironment("java.naming.ldap.typesOnly", "true");
    print(text(p.getAttributes("cn=Anna Beispiel")));
    p.close();
  }

  static void search() throws Exception
  {
    DirContext c = open(false);
    list(c.list(""));
    list(c.list("ou=people"));
    list(c.listBindings("ou=people"));
    SearchControls s = new SearchControls();
    list(c.search("ou=people", "(objectClass=*)", s));
    s.setReturningAttributes(new String[] { "sn" });
    s.setSearchScope(SearchControls.SUBTREE_SCOPE);
    list(c.search("", "sn=Te*", s));
    list(c.search("ou=people", "(|(sn=test)(cn=slash*))", s));
    s.setSearchScope(SearchControls.OBJECT_SCOPE);
    list(c.search("ou=people", "(objectClass=*)", s));
    list(c.search("ou=people", new BasicAttributes("sn", "Beispiel")));
    list(c.search("ou=people", new BasicAttributes("mail", null), new String[] { "mail" }));
    list(c.search("ou=people", null));
    s = new SearchControls();
    s.setReturningObjFlag(true);
    s.setReturningAttributes(new String[] { "cn" });
    NamingEnumeration e = c.search("ou=people", "(cn={0})", new Object[] { "Slash/Quote\"Comma, Inc." }, s);
    SearchResult r = (SearchResult) e.next();
    print(r.getName() + " " + ((Context) r.getObject()).getNameInNamespace());
    print(text(((DirContext) c.lookup("ou=people")).getAttributes(r.getName())));
    print(new Boolean(e.hasMore()));
    s = new SearchControls();
    list(c.search("ou=people", "(description={0})", new Object[] { "a (b) * c \\ d" }, s));
    // All of many, and only some of them
    e = c.search("ou=many", "(objectClass=person)", s);
    int n = 0;
    while (e.hasMoreElements())
      {
        e.nextElement();
        n++;
      }
    print(new Integer(n));
    e = c.search("ou=many", "(objectClass=person)", s);
    e.next();
    print(text(c.getAttributes("ou=work")));
    e.next();
    e.close();
    print(text(c.getAttributes("ou=work")));
    c.close();
  }

  static void filters() throws Exception
  {
    DirContext c = open(false);
    SearchControls s = new SearchControls();
    s.setReturningAttributes(new String[] { "sn" });
    String[] f = {
      "(cn=*Bei*l)", "(cn=A*a*)", "(&(objectClass=person)(!(sn=Test)))", 
      "(sn>=T)", "(sn<=C)", "(cn~=Peter Test)", "(ou:dn:=people)", "(cn:caseExactMatch:=Anna Beispiel)",
      "(description=Gr\u00fc\u00dfe*)", "(description=a \\28b\\29*)", "(cn=\\41nna*)", "(&)", "(jpegPhoto=\\ff\\d8*)",
      "(", "(cn=a", "cn", "(=a)"
    };
    for (int i = 0; i < f.length; i++)
      {
        print(f[i]);
        try
          {
            list(c.search("ou=people", f[i], s));
          }
        catch (InvalidSearchFilterException e)
          {
            print("  not a filter");
          }
        catch (IndexOutOfBoundsException e)
          {
            // (the JDK)
            print("  not a filter");
          }
      }
    list(c.search("ou=people", "(&(sn={1})(cn={0}*))", new Object[] { "Pet", "Test" }, s));
    try
      {
        c.search("ou=people", "(sn={3})", new Object[] { "x" }, s);
      }
    catch (NamingException e)
      {
        print(e.getClass().getName());
      }
    c.close();
  }

  static void name(NameParser p, String a, String b)
  {
    String s = a + " : ";
    try
      {
        Name x = p.parse(a), y = p.parse(b);
        s += x.size() + " " + x + " " + x.equals(y) + x.startsWith(y) + x.endsWith(y) + (x.hashCode() == y.hashCode());
        for (int i = 0; i < x.size(); i++)
          s += " [" + x.get(i) + "]";
        x.add("cn=new");
        s += " " + x.getPrefix(1) + " | " + x.getSuffix(1);
      }
    catch (NamingException e)
      {
        s += e.getClass().getName();
      }
    print(s);
  }

  static void names() throws Exception
  {
    DirContext c = open(false);
    NameParser p = c.getNameParser("");
    String[] n = {
      "cn=a,o=b", "CN=A, O=B", "cn=a\\,b,o=b", "cn=\"a,b\",o=b", "cn=a+sn=b,o=c", "SN=B+cn=a,o=c", "", "o=b", "cn=a",
      "cn=\\41,o=b", "a", "cn=a,,o=b", "cn=a;o=b", "cn=J\\C3\\BCrgen", "cn=J\u00fcrgen", "cn=a  b", "cn=A b", "=a", "cn=a\\",
      "cn=\"a", "cn=", "2.5.4.3=x"
    };
    for (int i = 0; i < n.length; i++)
      name(p, n[i], n[(i + 1) % n.length]);
    c.close();
  }

  static void limits() throws Exception
  {
    DirContext c = open(false);
    SearchControls s = new SearchControls();
    s.setCountLimit(5);
    NamingEnumeration e = c.search("ou=many", "(objectClass=*)", s);
    int i = 0;
    try
      {
        for (; e.hasMore(); i++)
          e.next();
      }
    catch (SizeLimitExceededException x)
      {
        print(i + " " + x);
      }
    c.close();
  }

  static void remove(DirContext c, String name) throws NamingException
  {
    try
      {
        for (NamingEnumeration e = c.list(name); e.hasMore();)
          {
            Name n = new CompositeName(name);
            remove(c, c.composeName(((NameClassPair) e.next()).getName(), name));
          }
        c.destroySubcontext(name);
      }
    catch (NameNotFoundException e)
      {
      }
  }

  static void change() throws Exception
  {
    DirContext c = (DirContext) open(true).lookup("ou=work");
    remove(c, "ou=change");
    Attributes a = new BasicAttributes(true);
    Attribute o = new BasicAttribute("objectClass", "organizationalUnit");
    a.put(o);
    DirContext d = c.createSubcontext("ou=change", a);
    print(d.getNameInNamespace() + " " + text(d.getAttributes("")) + " " + a.size());
    try
      {
        c.createSubcontext("ou=change", a);
      }
    catch (NameAlreadyBoundException e)
      {
        print(e);
      }
    a = new BasicAttributes(true);
    a.put("objectClass", "person");
    a.put("sn", "J\u00fcrgens");
    a.put("description", "first");
    d.bind("cn=J\u00fcrgen", null, a);
    print(text(d.getAttributes("cn=J\u00fcrgen")));
    ModificationItem[] m = {
      new ModificationItem(DirContext.ADD_ATTRIBUTE, new BasicAttribute("telephoneNumber", "123")),
      new ModificationItem(DirContext.REPLACE_ATTRIBUTE, new BasicAttribute("sn", "New")),
      new ModificationItem(DirContext.REMOVE_ATTRIBUTE, new BasicAttribute("description"))
    };
    d.modifyAttributes("cn=J\u00fcrgen", m);
    print(text(d.getAttributes("cn=J\u00fcrgen")));
    a = new BasicAttributes("telephoneNumber", "456");
    d.modifyAttributes("cn=J\u00fcrgen", DirContext.ADD_ATTRIBUTE, a);
    print(text(d.getAttributes("cn=J\u00fcrgen", new String[] { "telephoneNumber" })));
    d.modifyAttributes("cn=J\u00fcrgen", DirContext.REPLACE_ATTRIBUTE, new BasicAttributes("telephoneNumber", "789"));
    d.modifyAttributes("cn=J\u00fcrgen", DirContext.ADD_ATTRIBUTE, new BasicAttributes());
    print(text(d.getAttributes("cn=J\u00fcrgen", new String[] { "telephoneNumber" })));
    String[] wrong = { "nothing", "sn", "telephoneNumber" };
    for (int i = 0; i < wrong.length; i++)
      try
        {
          d.modifyAttributes("cn=J\u00fcrgen", i == 1 ? DirContext.REMOVE_ATTRIBUTE : DirContext.ADD_ATTRIBUTE,
                             i == 1 ? new BasicAttributes(new String("sn"), "New") : new BasicAttributes(wrong[i], "789"));
        }
      catch (NamingException e)
        {
          print(e);
        }
    d.rename("cn=J\u00fcrgen", "cn=Other");
    print(text(d.getAttributes("cn=Other", new String[] { "cn", "sn" })));
    c.addToEnvironment("java.naming.ldap.deleteRDN", "false");
    c.rename("cn=Other,ou=change", "cn=Moved");
    print(text(c.getAttributes("cn=Moved", new String[] { "cn", "sn" })));
    list(d.list(""));
    a = new BasicAttributes(true);
    a.put("objectClass", "person");
    a.put("sn", "Again");
    c.rebind("cn=Moved", null, a);
    print(text(c.getAttributes("cn=Moved")));
    d.bind("cn=Below", null, a);
    try
      {
        c.destroySubcontext("ou=change");
      }
    catch (NamingException e)
      {
        print(e);
      }
    c.unbind("cn=Moved");
    String[] gone = { "cn=Moved", "cn=x,ou=nothing" };
    for (int i = 0; i < 4; i++)
      try
        {
          if (i < 2)
            c.unbind(gone[i]);
          else
            c.destroySubcontext(gone[i - 2]);
          print(gone[i % 2] + " gone");
        }
      catch (NamingException e)
        {
          print(e);
        }
    remove(c, "ou=change");
    list(c.list(""));
    c.close();
    d.close();
    c = open(false);
    try
      {
        c.unbind("ou=work");
      }
    catch (NamingException e)
      {
        print(e);
      }
    c.close();
  }

  public static final class Maker implements javax.naming.spi.ObjectFactory
  {
    public Object getObjectInstance(Object info, Name name, Context ctx, Hashtable env)
    {
      Reference r = (Reference) info;
      return "made: " + r.getClassName() + " " + r.size() + " " + r.get("text").getContent() + " " + name + " "
        + text(r.get("bytes").getContent());
    }
  }

  static void objects() throws Exception
  {
    DirContext c = (DirContext) open(true).lookup("ou=work");
    remove(c, "cn=object");
    remove(c, "cn=ref");
    remove(c, "cn=container");
    ArrayList o = new ArrayList();
    o.add("one");
    o.add(new Integer(2));
    c.bind("cn=object", o);
    print(c.lookup("cn=object"));
    Attributes a = c.getAttributes("cn=object");
    a.remove("javaSerializedData");
    // (the JDK does not have the same interfaces)
    a.remove("javaClassNames");
    print(text(a));
    c.rebind("cn=object", new Integer(42));
    print(c.lookup("cn=object") + " " + c.lookupLink("cn=object"));
    c.rebind("cn=object", "text", new BasicAttributes("description", "with more"));
    print(c.lookup("cn=object") + " " + c.getAttributes("cn=object").get("description"));
    Reference r = new Reference("a.Class", "LdapTest$Maker", null);
    r.add(new StringRefAddr("text", "first # one"));
    r.add(new BinaryRefAddr("bytes", new byte[] { 1, 2, -3, 4 }));
    c.bind("cn=ref", r);
    print(c.lookup("cn=ref"));
    a = c.getAttributes("cn=ref");
    Attribute x = a.remove("javaReferenceAddress");
    print(text(a) + " " + x.size() + " " + x.contains("#0#text#first # one"));
    c.createSubcontext("cn=container").close();
    print(text(c.getAttributes("cn=container")));
    list(c.list(""));
    list(c.listBindings(""));
    SearchControls s = new SearchControls();
    s.setReturningObjFlag(true);
    s.setReturningAttributes(new String[] { "cn" });
    NamingEnumeration e = c.search("", "(cn=object)", s);
    print(((SearchResult) e.next()).toString());
    e.close();
    try
      {
        c.bind("cn=no", new Object());
      }
    catch (Exception x2)
      {
        print(x2.getClass().getName());
      }
    c.unbind("cn=object");
    c.unbind("cn=ref");
    c.unbind("cn=container");
    c.close();
  }

  static void referrals() throws Exception
  {
    String[] how = { null, "ignore", "follow", "throw" };
    for (int i = 0; i < how.length; i++)
      {
        print(how[i]);
        Hashtable env = env(false);
        if (how[i] != null)
          env.put(Context.REFERRAL, how[i]);
        DirContext c = new InitialDirContext(env);
        list(c.list("ou=refs"));
        SearchControls s = new SearchControls();
        s.setSearchScope(SearchControls.SUBTREE_SCOPE);
        s.setReturningAttributes(new String[] { "ou", "sn" });
        list(c.search("ou=refs", "(objectClass=*)", s));
        try
          {
            list(c.search("ou=other,ou=refs", "(objectClass=*)", s));
          }
        catch (ReferralException e)
          {
            print(text(e));
            list(((DirContext) e.getReferralContext()).search("ou=other,ou=refs", "(objectClass=*)", s));
          }
        try
          {
            print(text(c.getAttributes("ou=other,ou=refs", new String[] { "ou", "description" })));
          }
        catch (ReferralException e)
          {
            print(text(e) + " " + e.getReferralInfo().toString().endsWith("/ou=other,dc=elsewhere"));
            DirContext d = (DirContext) e.getReferralContext();
            print(text(d.getAttributes("ou=other,ou=refs", new String[] { "ou", "description" })));
            d.close();
            print(new Boolean(e.skipReferral()));
          }
        try
          {
            print(text(c.getAttributes("cn=Far Away,ou=other,ou=refs", new String[] { "sn" })));
          }
        catch (ReferralException e)
          {
            print(text(((DirContext) e.getReferralContext()).getAttributes("")));
          }
        catch (NamingException e)
          {
            print(text(e));
          }
        c.close();
      }
    // As in the tutorial
    Hashtable env = env(false);
    env.put(Context.REFERRAL, "throw");
    DirContext c = new InitialDirContext(env);
    SearchControls s = new SearchControls();
    s.setSearchScope(SearchControls.SUBTREE_SCOPE);
    s.setReturningAttributes(new String[] { "ou" });
    ArrayList all = new ArrayList();
    for (boolean more = true; more;)
      {
        try
          {
            for (NamingEnumeration e = c.search("ou=refs", "(objectClass=*)", s); e.hasMore();)
              all.add(((SearchResult) e.next()).getAttributes().toString());
            more = false;
          }
        catch (ReferralException e)
          {
            all.add("referral");
            c = (DirContext) e.getReferralContext();
          }
      }
    print(all);
  }

  static void urls() throws Exception
  {
    String url = "ldap://" + host + ":" + port + "/";
    Context c = new InitialContext();
    print(((Context) c.lookup(url + "ou=people," + BASE)).getNameInNamespace());
    list(c.list(url + BASE));
    print(((Context) c.lookup(url + "cn=Slash%2fQuote%5c%22Comma%5c%2c%20Inc.,ou=people," + BASE)).getNameInNamespace());
    DirContext d = new InitialDirContext();
    print(text(d.getAttributes(url + "ou=people," + BASE)));
    list(d.search(url + "ou=people," + BASE, "(sn=Test)", null));
    try
      {
        c.lookup(url + "ou=nothing," + BASE);
      }
    catch (NameNotFoundException e)
      {
        print(e);
      }
    Reference r = new Reference("x", new StringRefAddr("URL", url + "ou=people," + BASE));
    print(((Context) javax.naming.spi.NamingManager.getObjectInstance(r, null, null, new Hashtable())).getNameInNamespace());
  }

  static Control control(final String id, final boolean critical, final byte[] value)
  {
    return new Control()
      {
        public String getID()
        {
          return id;
        }

        public boolean isCritical()
        {
          return critical;
        }

        public byte[] getEncodedValue()
        {
          return value;
        }
      };
  }

  static void controls() throws Exception
  {
    LdapContext c = new InitialLdapContext(env(false), null);
    // Pages with 50 entries (RFC 2696)
    byte[] cookie = new byte[0];
    do
      {
        byte[] v = new byte[7 + cookie.length];
        v[0] = 0x30;
        v[1] = (byte) (5 + cookie.length);
        v[2] = 2;
        v[3] = 1;
        v[4] = 50;
        v[5] = 4;
        v[6] = (byte) cookie.length;
        System.arraycopy(cookie, 0, v, 7, cookie.length);
        c.setRequestControls(new Control[] { control("1.2.840.113556.1.4.319", true, v) });
        int n = 0;
        for (NamingEnumeration e = c.search("ou=many", "(objectClass=person)", null); e.hasMore(); e.next())
          n++;
        Control[] r = c.getResponseControls();
        print(n + " " + r.length + " " + r[0].getID() + " " + r[0].isCritical());
        v = r[0].getEncodedValue();
        // 30 len 02 len size 04 len cookie
        int at = 4 + v[3];
        cookie = new byte[v[at + 1]];
        System.arraycopy(v, at + 2, cookie, 0, cookie.length);
      }
    while (cookie.length > 0);
    c.setRequestControls(new Control[] { control("1.2.3.4", true, null) });
    try
      {
        c.getAttributes("");
      }
    catch (NamingException e)
      {
        print(e);
      }
    print(c.getRequestControls()[0].getID() + " " + c.getConnectControls());
    c.setRequestControls(new Control[] { control("1.2.3.4", false, null) });
    print(c.getAttributes("ou=work", new String[] { "ou" }) + " " + c.getResponseControls());
    c.close();
  }

  static void schema() throws Exception
  {
    DirContext c = open(false);
    DirContext s = c.getSchema("");
    ArrayList names = new ArrayList();
    for (NamingEnumeration e = s.list(""); e.hasMore();)
      names.add(((NameClassPair) e.next()).getName());
    Collections.sort(names);
    print(names);
    DirContext p = (DirContext) s.lookup("ClassDefinition/person");
    print(text(p.getAttributes("")));
    print(text(s.getAttributes("AttributeDefinition/cn")));
    print(text(s.getAttributes("AttributeDefinition/telephoneNumber")));
    print(text(s.getAttributes("SyntaxDefinition/1.3.6.1.4.1.1466.115.121.1.15")));
    print(text(s.getAttributes("MatchingRule/caseIgnoreMatch")));
    try
      {
        s.lookup("ClassDefinition/nothing");
      }
    catch (NameNotFoundException e)
      {
        print("no such class");
      }
    names.clear();
    for (NamingEnumeration e = c.getSchemaClassDefinition("cn=Anna Beispiel,ou=people").list(""); e.hasMore();)
      names.add(((NameClassPair) e.next()).getName());
    Collections.sort(names);
    print(names);
    Attribute a = c.getAttributes("cn=Anna Beispiel,ou=people").get("sn");
    print(text(a.getAttributeDefinition().getAttributes("", new String[] { "NAME", "SUP" })));
    a = c.getAttributes("cn=Peter Test,ou=people").get("jpegPhoto");
    print(text(a.getAttributeSyntaxDefinition().getAttributes("", new String[] { "DESC" })));
    NamingEnumeration e = s.search("ClassDefinition", new BasicAttributes("NAME", "person"));
    print(((SearchResult) e.next()).getName());
    c.close();
  }

  static void errors() throws Exception
  {
    DirContext c = open(false);
    String[] names = { "ou=nothing", "cn=a,ou=nothing", "bad", "cn=a/b", "\"cn=a" };
    for (int i = 0; i < names.length; i++)
      for (int k = 0; k < 3; k++)
        try
          {
            if (k == 0)
              c.lookup(names[i]);
            else if (k == 1)
              c.getAttributes(names[i]);
            else
              c.list(names[i]);
            print("found?");
          }
        catch (NamingException e)
          {
            // (what is behind a "/" belongs to nobody)
            print(i < 3 ? e.toString() : names[i] + ": NamingException");
          }
    try
      {
        c.bind("cn=x", null);
      }
    catch (IllegalArgumentException e)
      {
        print("nothing to bind");
      }
    c.close();
    DirContext a = open(true);
    Attributes bad = new BasicAttributes("objectClass", "person");
    try
      {
        a.createSubcontext("cn=incomplete,ou=work", bad);
      }
    catch (NamingException e)
      {
        print(e);
      }
    bad.put("sn", new Integer(1));
    try
      {
        a.createSubcontext("cn=number,ou=work", bad);
      }
    catch (InvalidAttributeValueException e)
      {
        print(e);
      }
    a.close();
  }

  static final class Reader extends Thread
  {
    final DirContext ctx;
    int found;
    Exception problem;

    Reader(DirContext ctx)
    {
      this.ctx = ctx;
    }

    public void run()
    {
      try
        {
          for (int i = 0; i < 3; i++)
            {
              for (NamingEnumeration e = ctx.search("ou=many", "(sn=P1)", null); e.hasMore(); e.next())
                found++;
              ctx.getAttributes("ou=work");
            }
        }
      catch (Exception e)
        {
          problem = e;
        }
    }
  }

  /** Several threads with one connection */
  static void parallel() throws Exception
  {
    DirContext c = open(false);
    Reader[] r = new Reader[4];
    for (int i = 0; i < r.length; i++)
      (r[i] = new Reader(c)).start();
    for (int i = 0; i < r.length; i++)
      {
        r[i].join();
        print(r[i].found + " " + r[i].problem);
      }
    c.close();
  }

  /** "Who am I?" (RFC 2532) */
  public static final class Who implements ExtendedRequest, ExtendedResponse
  {
    byte[] value;

    public String getID()
    {
      return "1.3.6.1.4.1.4203.1.11.3";
    }

    public byte[] getEncodedValue()
    {
      return value;
    }

    public ExtendedResponse createExtendedResponse(String id, byte[] berValue, int offset, int length)
    {
      Who w = new Who();
      w.value = new byte[length];
      if (length > 0)
        System.arraycopy(berValue, offset, w.value, 0, length);
      return w;
    }
  }

  static void extended() throws Exception
  {
    LdapContext c = new InitialLdapContext(env(true), null);
    byte[] b = c.extendedOperation(new Who()).getEncodedValue();
    print(new String(b));
    c.close();
  }

  /** ldaps: and StartTls. The root is not a usual one: see ci/ldap-test.sh */
  static void tls() throws Exception
  {
    Hashtable env = env(true);
    env.put(Context.PROVIDER_URL, "ldaps://" + host + ":" + (port + 1) + "/" + BASE);
    DirContext c = new InitialDirContext(env);
    print("ldaps " + text(c.getAttributes("cn=Peter Test,ou=people", new String[] { "userPassword" })));
    c.close();
    env.put(Context.PROVIDER_URL, "ldap://" + host + ":" + (port + 1) + "/" + BASE);
    env.put(Context.SECURITY_PROTOCOL, "ssl");
    c = new InitialDirContext(env);
    print("ssl " + text(c.getAttributes("", new String[] { "o" })));
    c.close();
    // The certificate is for localhost only
    env.put(Context.PROVIDER_URL, "ldaps://127.0.0.1:" + (port + 1) + "/" + BASE);
    try
      {
        new InitialDirContext(env);
        print("wrong name accepted");
      }
    catch (CommunicationException e)
      {
        print("wrong name refused");
      }
    LdapContext l = new InitialLdapContext(env(false), null);
    StartTlsResponse t = (StartTlsResponse) l.extendedOperation(new StartTlsRequest());
    t.negotiate();
    l.addToEnvironment(Context.SECURITY_AUTHENTICATION, "simple");
    l.addToEnvironment(Context.SECURITY_PRINCIPAL, "cn=admin," + BASE);
    l.addToEnvironment(Context.SECURITY_CREDENTIALS, "geheim");
    print("StartTls " + text(l.getAttributes("cn=Peter Test,ou=people", new String[] { "userPassword" })));
    // The password must never go to a new connection without TLS
    LdapContext other = l.newInstance(null);
    other.close();
    try
      {
        other.getAttributes("");
        print("without TLS");
      }
    catch (NamingException e)
      {
        print(e.getClass().getName());
      }
    t.close();
    l.close();
  }

  public static void main(String[] args) throws Exception
  {
    if (args.length == 0)
      args = ALL;
    for (int i = 0; i < args.length; i++)
      {
        print("--- " + args[i]);
        try
          {
            LdapTest.class.getDeclaredMethod(args[i], new Class[0]).invoke(null, new Object[0]);
          }
        catch (java.lang.reflect.InvocationTargetException e)
          {
            print("FAILED " + e.getTargetException());
            e.getTargetException().printStackTrace();
          }
      }
    print("--- end");
  }
}
