/*
 * Copyright (C) 2026 Peter Werno
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, see
 * <https://www.gnu.org/licenses/>.
 *
 * Peter Werno <pwerno@gmx.de>
 */

package de.jamiga.ldap;

import java.io.IOException;
import java.util.ArrayList;
import java.util.Hashtable;
import java.util.StringTokenizer;
import javax.naming.AuthenticationNotSupportedException;
import javax.naming.CommunicationException;
import javax.naming.CompositeName;
import javax.naming.ConfigurationException;
import javax.naming.Context;
import javax.naming.InvalidNameException;
import javax.naming.Name;
import javax.naming.NameNotFoundException;
import javax.naming.NameParser;
import javax.naming.NamingEnumeration;
import javax.naming.NamingException;
import javax.naming.PartialResultException;
import javax.naming.directory.Attribute;
import javax.naming.directory.Attributes;
import javax.naming.directory.BasicAttribute;
import javax.naming.directory.BasicAttributes;
import javax.naming.directory.DirContext;
import javax.naming.directory.InvalidAttributeValueException;
import javax.naming.directory.InvalidAttributesException;
import javax.naming.directory.ModificationItem;
import javax.naming.directory.SearchControls;
import javax.naming.directory.SchemaViolationException;
import javax.naming.ldap.Control;
import javax.naming.ldap.ControlFactory;
import javax.naming.ldap.ExtendedRequest;
import javax.naming.ldap.ExtendedResponse;
import javax.naming.ldap.LdapContext;
import javax.naming.spi.DirStateFactory;
import javax.naming.spi.DirectoryManager;
import javax.net.SocketFactory;
import javax.net.ssl.SSLSocketFactory;

/**
 * An entry of a directory with those below it. Contexts that came from the
 * same one use the same connection; it is opened again if it is lost.
 */
public class LdapCtx implements LdapContext
{
  static final int IGNORE = 0, FOLLOW = 1, THROW = 2;

  private static final String CONNECT_CONTROLS = "java.naming.ldap.control.connect";

  /** Is not changed but replaced: several contexts have the same */
  private Hashtable env;
  private final LdapUrl[] servers;
  private final String dn;
  private Connection connection;
  /** The same for all contexts with the same user, see Connection.login */
  private Object login;
  /** The program used StartTls: a new connection would be without, and show the password to all */
  private boolean negotiated;
  private Control[] connectControls;
  private Control[] requestControls;
  private Control[] responseControls;
  private Schema schema;

  /**
   * From a referral: the name of all operations is that of the URL, and it
   * may say more about a search
   */
  LdapUrl referral;
  private String referralName;
  /** The referrals that come after this one, or null */
  LdapReferral others;
  private int hops;

  /** Opens a connection to the first of the servers that answers */
  LdapCtx(Hashtable env, LdapUrl[] servers) throws NamingException
  {
    this.env = env == null ? new Hashtable() : (Hashtable) env.clone();
    this.servers = servers;
    dn = servers[0].dn;
    login = new Object();
    connectControls = (Control[]) this.env.get(CONNECT_CONTROLS);
    connection();
  }

  /** For Urls: without a server */
  LdapCtx(Hashtable env)
  {
    this.env = env == null ? new Hashtable() : (Hashtable) env.clone();
    servers = null;
    dn = "";
  }

  /** Another entry of the same server */
  LdapCtx(LdapCtx parent, String dn)
  {
    synchronized (parent)
      {
        env = parent.env;
        servers = parent.servers;
        login = parent.login;
        connectControls = parent.connectControls;
        connection = parent.connection == null ? null : parent.connection.use();
        negotiated = parent.negotiated;
      }
    this.dn = dn;
  }

  /** For LdapReferral */
  static LdapCtx forReferral(LdapCtx from, Hashtable env, String url, String name, Control[] controls)
    throws NamingException
  {
    LdapUrl u = new LdapUrl(url);
    LdapCtx c = new LdapCtx(env, new LdapUrl[] { u });
    c.referral = u;
    c.referralName = u.dn.length() > 0 ? u.dn : name;
    c.requestControls = controls;
    c.hops = from.hops + 1;
    return c;
  }

  /** Do the names of the entries mean nothing to the program? */
  boolean isElsewhere()
  {
    return hops > 0;
  }

  /** For Factory: as if a referral had led to this URL */
  void useUrl(LdapUrl url)
  {
    referral = url;
    referralName = url.dn;
  }

  // --- settings ---

  private String setting(String name)
  {
    Object o = env.get(name);
    return o == null ? null : o.toString();
  }

  private int number(String name, int otherwise)
  {
    try
      {
        String s = setting(name);
        return s == null ? otherwise : Integer.parseInt(s.trim());
      }
    catch (NumberFormatException e)
      {
        return otherwise;
      }
  }

  int referrals()
  {
    String s = setting(REFERRAL);
    return "follow".equals(s) ? FOLLOW : "throw".equals(s) ? THROW : IGNORE;
  }

  Hashtable environment()
  {
    return env;
  }

  private static boolean isLogin(String name)
  {
    return name.startsWith("java.naming.security.");
  }

  public synchronized Object addToEnvironment(String propName, Object propVal) throws NamingException
  {
    if (propVal == null)
      return removeFromEnvironment(propName);
    Hashtable all = (Hashtable) env.clone();
    Object old = all.put(propName, propVal);
    changed(all, propName, ! propVal.equals(old));
    return old;
  }

  public synchronized Object removeFromEnvironment(String propName) throws NamingException
  {
    Hashtable all = (Hashtable) env.clone();
    Object old = all.remove(propName);
    changed(all, propName, old != null);
    return old;
  }

  /** The next operation logs in again if that is necessary */
  private void changed(Hashtable all, String name, boolean different)
  {
    env = all;
    if (! different)
      return;
    if (isLogin(name))
      login = new Object();
    if (name.equals(SECURITY_PROTOCOL) || name.equals("java.naming.ldap.factory.socket"))
      leave();
  }

  public Hashtable getEnvironment() throws NamingException
  {
    return (Hashtable) env.clone();
  }

  // --- the connection ---

  private void leave()
  {
    if (connection != null)
      {
        negotiated |= connection.negotiated;
        connection.leave();
      }
    connection = null;
  }

  public synchronized void close() throws NamingException
  {
    leave();
  }

  synchronized Connection connection() throws NamingException
  {
    if (connection != null && connection.negotiated && ! connection.isBroken() && connection.login != login
        && connection.shared())
      throw new CommunicationException("Other contexts or results use the connection with StartTls, close them first");
    if (connection != null && (connection.isBroken() || connection.login != login && connection.shared()))
      leave();
    if (connection != null && connection.login == login)
      return connection;
    if (connection != null)
      {
        bind(connection);
        return connection;
      }
    if (negotiated)
      throw new CommunicationException("The connection with StartTls has ended; reconnect() opens one without TLS");
    NamingException problem = null;
    for (int i = 0; i < servers.length; i++)
      {
        try
          {
            connection = connect(servers[i]);
            bind(connection);
            return connection;
          }
        catch (NamingException e)
          {
            leave();
            // Another server would not like the password either
            if (! (e instanceof CommunicationException) && ! (e instanceof javax.naming.ServiceUnavailableException))
              throw e;
            problem = e;
          }
      }
    throw problem;
  }

  /** For Results: the one of the program, which may be newer than ours */
  synchronized void share(Connection c)
  {
    if (connection == c)
      return;
    leave();
    connection = c.use();
    negotiated = false;
  }

  private Connection connect(LdapUrl server) throws NamingException
  {
    boolean secure = server.secure || "ssl".equalsIgnoreCase(setting(SECURITY_PROTOCOL));
    String name = setting("java.naming.ldap.factory.socket");
    SocketFactory factory = null;
    if (name != null)
      try
        {
          factory = (SocketFactory) Class.forName(name, true, Thread.currentThread().getContextClassLoader())
            .getMethod("getDefault", new Class[0]).invoke(null, new Object[0]);
        }
      catch (Exception e)
        {
          Throwable cause = e instanceof java.lang.reflect.InvocationTargetException
            ? ((java.lang.reflect.InvocationTargetException) e).getTargetException() : e;
          throw Connection.because(new ConfigurationException("Cannot use the socket factory " + name), cause);
        }
    else if (secure)
      factory = SSLSocketFactory.getDefault();
    return new Connection(server.host, server.port, factory, secure,
                          ! Boolean.getBoolean("com.sun.jndi.ldap.object.disableEndpointIdentification"),
                          Math.max(0, number("com.sun.jndi.ldap.connect.timeout", 0)),
                          Math.max(0, number("com.sun.jndi.ldap.read.timeout", 0)));
  }

  /** Logs in */
  private void bind(Connection c) throws NamingException
  {
    Object user = env.get(SECURITY_PRINCIPAL), password = env.get(SECURITY_CREDENTIALS);
    String kind = setting(SECURITY_AUTHENTICATION);
    if (kind == null)
      kind = user == null ? "none" : "simple";
    boolean simple = false, none = false;
    for (StringTokenizer t = new StringTokenizer(kind); t.hasMoreTokens();)
      {
        String s = t.nextToken();
        simple |= s.equalsIgnoreCase("simple");
        none |= s.equalsIgnoreCase("none");
      }
    if (! simple && ! none)
      throw new AuthenticationNotSupportedException(kind);
    byte[] secret = ! simple || password == null ? new byte[0]
      : password instanceof byte[] ? (byte[]) password
      : Ber.utf8(password instanceof char[] ? new String((char[]) password) : password.toString());

    String wanted = setting("java.naming.ldap.version");
    c.version = "2".equals(wanted) ? 2 : 3;
    for (;;)
      {
        Ber b = new Ber();
        int start = b.begin(0x60);
        b.integer(Ber.INTEGER, c.version);
        b.string(simple && user != null ? user.toString() : "");
        b.octets(0x80, secret);
        b.finish(start);
        Answer a = ask(c, b.toByteArray(), BasicControl.encode(connectControls, false));
        responseControls = made(a.controls);
        if (a.code == Answer.OK)
          break;
        if (a.code == Answer.PROTOCOL_ERROR && c.version == 3 && wanted == null)
          c.version = 2;
        else
          throw a.code == Answer.REFERRAL ? new CommunicationException(a.message()) : a.exception(null);
      }
    c.login = login;
  }

  /** For operations with exactly one answer */
  private static Answer ask(Connection c, byte[] operation, byte[] controls) throws NamingException
  {
    Connection.Request r = c.send(operation, controls);
    try
      {
        return new Answer(c.answer(r));
      }
    catch (IOException e)
      {
        throw Connection.because(new CommunicationException(e.getMessage()), e);
      }
    finally
      {
        c.forget(r);
      }
  }

  public void reconnect(Control[] connCtls) throws NamingException
  {
    synchronized (this)
      {
        connectControls = connCtls == null ? null : (Control[]) connCtls.clone();
        Hashtable all = (Hashtable) env.clone();
        if (connCtls == null)
          all.remove(CONNECT_CONTROLS);
        else
          all.put(CONNECT_CONTROLS, connectControls);
        env = all;
        login = new Object();
        if (connection != null && (connection.isBroken() || connection.shared()))
          leave();
        negotiated = false;
      }
    connection();
  }

  // --- controls ---

  private static Control[] copy(Control[] c)
  {
    return c == null ? null : (Control[]) c.clone();
  }

  /** The classes of the program for the controls from the server */
  Control[] made(Control[] c) throws NamingException
  {
    for (int i = 0; c != null && i < c.length; i++)
      c[i] = ControlFactory.getControlInstance(c[i], this, env);
    return c;
  }

  public Control[] getConnectControls()
  {
    return copy(connectControls);
  }

  public void setRequestControls(Control[] requestControls)
  {
    this.requestControls = copy(requestControls);
  }

  public Control[] getRequestControls()
  {
    return copy(requestControls);
  }

  public Control[] getResponseControls()
  {
    return copy(responseControls);
  }

  void setResponseControls(Control[] c) throws NamingException
  {
    responseControls = made(c);
  }

  public LdapContext newInstance(Control[] reqCtls) throws NamingException
  {
    LdapCtx c = new LdapCtx(this, dn);
    c.requestControls = copy(reqCtls);
    return c;
  }

  byte[] controls()
  {
    return BasicControl.encode(requestControls, referrals() == IGNORE);
  }

  // --- names ---

  /** The name as LDAP knows it, without that of the context */
  private static String relative(Name name) throws NamingException
  {
    if (! (name instanceof CompositeName))
      return name.toString();
    int n = name.size();
    while (n > 1 && name.get(n - 1).length() == 0)
      n--;
    if (n > 1)
      throw fill(new InvalidNameException("There is no other naming system behind LDAP (a \"/\" in a name needs a \"\\\")"),
                 name, null);
    return n == 0 ? "" : name.get(0);
  }

  private static String join(String name, String prefix)
  {
    return name.length() == 0 ? prefix : prefix.length() == 0 ? name : name + "," + prefix;
  }

  String full(Name name) throws NamingException
  {
    return referralName != null ? referralName : join(relative(name), dn);
  }

  static Name composite(String s) throws NamingException
  {
    return new CompositeName(s);
  }

  static NamingException fill(NamingException e, Name name, Object resolved)
  {
    if (e.getRemainingName() == null)
      e.setRemainingName(name);
    if (e.getResolvedObj() == null)
      e.setResolvedObj(resolved);
    return e;
  }

  public String getNameInNamespace()
  {
    return dn;
  }

  public NameParser getNameParser(Name name)
  {
    return Dn.PARSER;
  }

  public NameParser getNameParser(String name)
  {
    return Dn.PARSER;
  }

  public Name composeName(Name name, Name prefix) throws NamingException
  {
    String s = join(relative(name), relative(prefix));
    CompositeName c = new CompositeName();
    if (s.length() > 0)
      c.add(s);
    return c;
  }

  public String composeName(String name, String prefix) throws NamingException
  {
    return composeName(composite(name), composite(prefix)).toString();
  }

  // --- operations ---

  /** Writes a request for an entry. After a referral it is written again. */
  private static abstract class Operation
  {
    abstract void encode(Ber b, String dn) throws NamingException;

    /** There is no such entry, but maybe that is what the program wants */
    boolean isDone(Answer a, String dn) throws NamingException
    {
      return false;
    }
  }

  private void perform(Operation op, Name name) throws NamingException
  {
    perform(op, full(name), name);
  }

  private void perform(Operation op, String target, Name name) throws NamingException
  {
    Answer a;
    try
      {
        Ber b = new Ber();
        op.encode(b, target);
        a = ask(connection(), b.toByteArray(), controls());
        setResponseControls(a.controls);
      }
    catch (NamingException e)
      {
        throw fill(e, name, this);
      }
    if (a.code == Answer.OK || a.code == Answer.NO_SUCH_OBJECT && op.isDone(a, target))
      return;
    if (a.code != Answer.REFERRAL)
      throw fill(a.exception(name), name, this);
    if (referrals() == IGNORE)
      throw fill(new PartialResultException(a.message()), name, this);
    LdapReferral r = new LdapReferral(this, a, target);
    fill(r, name, this);
    if (referrals() == THROW)
      throw r;
    LdapCtx c = follow(r);
    try
      {
        c.perform(op, c.referralName, name);
      }
    finally
      {
        c.close();
      }
  }

  LdapCtx follow(LdapReferral r) throws NamingException
  {
    int most = number("java.naming.ldap.referral.limit", 10);
    if (most > 0 && hops >= most)
      throw new javax.naming.LimitExceededException("Referral limit exceeded");
    return r.context(env, requestControls);
  }

  // --- looking ---

  private static final SearchControls ENTRY =
    new SearchControls(SearchControls.OBJECT_SCOPE, 0, 0, null, false, false);

  /** A request for entries */
  byte[] searchRequest(String target, String filter, SearchControls cons, String[] ids) throws NamingException
  {
    Ber b = new Ber();
    int start = b.begin(0x63);
    b.string(target);
    b.integer(Ber.ENUMERATED, referral != null && referral.scope >= 0 ? referral.scope : cons.getSearchScope());
    String deref = setting("java.naming.ldap.derefAliases");
    b.integer(Ber.ENUMERATED, "never".equals(deref) ? 0 : "searching".equals(deref) ? 1 : "finding".equals(deref) ? 2 : 3);
    b.integer(Ber.INTEGER, (int) Math.min(Integer.MAX_VALUE, Math.max(0, cons.getCountLimit())));
    b.integer(Ber.INTEGER, (int) ((Math.max(0, cons.getTimeLimit()) + 999L) / 1000));
    b.bool(Ber.BOOLEAN, "true".equalsIgnoreCase(setting("java.naming.ldap.typesOnly")));
    Filter.parse(referral != null && referral.filter != null ? referral.filter : filter).encode(b);
    int list = b.begin(Ber.SEQUENCE);
    if (referral != null && referral.attributes != null)
      ids = referral.attributes;
    if (ids != null && ids.length == 0)
      b.string("1.1");                                  // none
    for (int i = 0; ids != null && i < ids.length; i++)
      b.string(ids[i]);
    b.finish(list);
    b.finish(start);
    return b.toByteArray();
  }

  private Results search(Name name, int kind, String filter, SearchControls cons) throws NamingException
  {
    try
      {
        return new Results(this, full(name), name, kind, filter, cons);
      }
    catch (NamingException e)
      {
        throw fill(e, name, this);
      }
  }

  /** The attributes of one entry */
  private Attributes read(Name name, String[] ids) throws NamingException
  {
    SearchControls cons = ENTRY;
    if (ids != null)
      {
        cons = new SearchControls();
        cons.setSearchScope(SearchControls.OBJECT_SCOPE);
        cons.setReturningAttributes(ids);
      }
    Results r = search(name, Results.ENTRIES, "(objectClass=*)", cons);
    try
      {
        if (! r.hasMore())
          return new BasicAttributes(true);
        return r.entry().getAttributes();
      }
    catch (NamingException e)
      {
        throw fill(e, name, this);
      }
    finally
      {
        r.close();
      }
  }

  public Attributes getAttributes(Name name) throws NamingException
  {
    return getAttributes(name, null);
  }

  public Attributes getAttributes(Name name, String[] attrIds) throws NamingException
  {
    return read(name, attrIds);
  }

  public Object lookup(Name name) throws NamingException
  {
    // (this one, with a connection and settings of its own)
    Attributes attrs = read(name, null);
    Object o = Stored.decode(attrs, this);
    return object(o != null ? o : new LdapCtx(this, full(name)), name, attrs);
  }

  /** What the factories of the program make of an object */
  Object object(Object o, Name name, Attributes attrs) throws NamingException
  {
    try
      {
        return DirectoryManager.getObjectInstance(o, name, this, env, attrs);
      }
    catch (NamingException e)
      {
        throw e;
      }
    catch (Exception e)
      {
        throw fill(Connection.because(new NamingException("problem generating object using object factory"), e), name, this);
      }
  }

  public Object lookupLink(Name name) throws NamingException
  {
    return lookup(name);
  }

  public NamingEnumeration list(Name name) throws NamingException
  {
    SearchControls cons = new SearchControls();
    cons.setReturningAttributes(new String[] { "objectClass", "javaClassName" });
    return search(name, Results.NAMES, "(objectClass=*)", cons);
  }

  public NamingEnumeration listBindings(Name name) throws NamingException
  {
    return search(name, Results.BINDINGS, "(objectClass=*)", new SearchControls());
  }

  public NamingEnumeration search(Name name, Attributes matching, String[] attrs) throws NamingException
  {
    SearchControls cons = new SearchControls();
    cons.setReturningAttributes(attrs);
    return search(name, Results.ENTRIES, Filter.of(matching), cons);
  }

  public NamingEnumeration search(Name name, Attributes matching) throws NamingException
  {
    return search(name, matching, null);
  }

  public NamingEnumeration search(Name name, String filter, SearchControls cons) throws NamingException
  {
    return search(name, Results.ENTRIES, filter, cons == null ? new SearchControls() : cons);
  }

  public NamingEnumeration search(Name name, String filter, Object[] args, SearchControls cons)
    throws NamingException
  {
    return search(name, Filter.format(filter, args), cons);
  }

  // --- changing ---

  private static byte[] value(Attribute a, Object v) throws NamingException
  {
    if (v instanceof byte[])
      return (byte[]) v;
    if (v instanceof String)
      return Ber.utf8((String) v);
    throw new InvalidAttributeValueException("Malformed '" + a.getID() + "' attribute value");
  }

  private static void encode(Ber b, Attribute a, boolean needed) throws NamingException
  {
    int one = b.begin(Ber.SEQUENCE);
    b.string(a.getID());
    int set = b.begin(Ber.SET);
    if (needed && a.size() == 0)
      throw new InvalidAttributeValueException("'" + a.getID() + "' has no values.");
    for (int i = 0; i < a.size(); i++)
      b.octets(Ber.OCTETS, value(a, a.get(i)));
    b.finish(set);
    b.finish(one);
  }

  private void add(Name name, final Attributes attrs) throws NamingException
  {
    perform(new Operation()
      {
        void encode(Ber b, String dn) throws NamingException
        {
          int start = b.begin(0x68);
          b.string(dn);
          int list = b.begin(Ber.SEQUENCE);
          for (NamingEnumeration e = attrs.getAll(); e.hasMore();)
            LdapCtx.encode(b, (Attribute) e.next(), true);
          b.finish(list);
          b.finish(start);
        }
      }, name);
  }

  /** Attributes whose names have no upper and lower case: a copy */
  private static Attributes ownCopy(Attributes attrs) throws NamingException
  {
    Attributes all = new BasicAttributes(true);
    for (NamingEnumeration e = attrs == null ? null : attrs.getAll(); e != null && e.hasMore();)
      all.put((Attribute) ((Attribute) e.next()).clone());
    return all;
  }

  public void bind(Name name, Object obj, Attributes attrs) throws NamingException
  {
    if (obj == null && attrs == null)
      throw new IllegalArgumentException("cannot bind null object with no attributes");
    if (relative(name).length() == 0 && referralName == null)
      throw fill(new InvalidNameException("Cannot bind an empty name"), name, this);
    DirStateFactory.Result r = DirectoryManager.getStateToBind(obj, name, this, env, attrs);
    Attributes all = ownCopy(r.getAttributes());
    Stored.encode(r.getObject(), all, setting("java.naming.ldap.ref.separator"));
    Dn.addTo(all, full(name));
    add(name, all);
  }

  public void bind(Name name, Object obj) throws NamingException
  {
    bind(name, obj, null);
  }

  public void rebind(Name name, Object obj, Attributes attrs) throws NamingException
  {
    if (obj == null && attrs == null)
      throw new IllegalArgumentException("cannot bind null object with no attributes");
    Attributes old;
    try
      {
        old = read(name, null);
      }
    catch (NameNotFoundException e)
      {
        bind(name, obj, attrs);
        return;
      }
    // Without new attributes the old ones stay
    if (attrs == null)
      {
        Stored.remove(old);
        attrs = old;
      }
    unbind(name);
    bind(name, obj, attrs);
  }

  public void rebind(Name name, Object obj) throws NamingException
  {
    rebind(name, obj, null);
  }

  public void unbind(Name name) throws NamingException
  {
    perform(new Operation()
      {
        void encode(Ber b, String dn)
        {
          b.string(0x4a, dn);
        }

        boolean isDone(Answer a, String dn) throws NamingException
        {
          // The server knows the entry above it
          Dn d = new Dn(dn);
          return ! d.isEmpty() && a.matched.length() > 0 && new Dn(a.matched).equals(d.getPrefix(d.size() - 1));
        }
      }, name);
  }

  public void destroySubcontext(Name name) throws NamingException
  {
    unbind(name);
  }

  public DirContext createSubcontext(Name name, Attributes attrs) throws NamingException
  {
    Attributes all = ownCopy(attrs);
    if (all.size() == 0)
      {
        Attribute c = new BasicAttribute("objectClass", "top");
        c.add("javaContainer");
        all.put(c);
      }
    Dn.addTo(all, full(name));
    add(name, all);
    return new LdapCtx(this, full(name));
  }

  public Context createSubcontext(Name name) throws NamingException
  {
    return createSubcontext(name, null);
  }

  public void rename(Name oldName, Name newName) throws NamingException
  {
    final Dn from = new Dn(full(oldName)), to = new Dn(join(relative(newName), dn));
    if (from.isEmpty() || to.isEmpty())
      throw fill(new InvalidNameException("Cannot rename an empty name"), oldName, this);
    final String first = to.get(to.size() - 1);
    final Name above = to.getPrefix(to.size() - 1);
    final boolean moves = ! above.equals(from.getPrefix(from.size() - 1));
    final boolean delete = ! "false".equalsIgnoreCase(setting("java.naming.ldap.deleteRDN"));
    perform(new Operation()
      {
        void encode(Ber b, String dn)
        {
          int start = b.begin(0x6c);
          b.string(dn);
          b.string(first);
          b.bool(Ber.BOOLEAN, delete);
          if (moves)
            b.string(0x80, above.toString());
          b.finish(start);
        }
      }, oldName);
  }

  public void modifyAttributes(Name name, final ModificationItem[] mods) throws NamingException
  {
    if (mods == null || mods.length == 0)
      return;
    perform(new Operation()
      {
        void encode(Ber b, String dn) throws NamingException
        {
          int start = b.begin(0x66);
          b.string(dn);
          int list = b.begin(Ber.SEQUENCE);
          for (int i = 0; i < mods.length; i++)
            {
              int kind = mods[i].getModificationOp(), one = b.begin(Ber.SEQUENCE);
              b.integer(Ber.ENUMERATED, kind == ADD_ATTRIBUTE ? 0 : kind == REMOVE_ATTRIBUTE ? 1 : 2);
              LdapCtx.encode(b, mods[i].getAttribute(), kind == ADD_ATTRIBUTE);
              b.finish(one);
            }
          b.finish(list);
          b.finish(start);
        }
      }, name);
  }

  public void modifyAttributes(Name name, int op, Attributes attrs) throws NamingException
  {
    if (attrs == null || attrs.size() == 0)
      return;
    ArrayList list = new ArrayList();
    for (NamingEnumeration e = attrs.getAll(); e.hasMore();)
      list.add(new ModificationItem(op, (Attribute) e.next()));
    modifyAttributes(name, (ModificationItem[]) list.toArray(new ModificationItem[list.size()]));
  }

  public ExtendedResponse extendedOperation(final ExtendedRequest request) throws NamingException
  {
    Ber b = new Ber();
    int start = b.begin(0x77);
    b.string(0x80, request.getID());
    byte[] value = request.getEncodedValue();
    if (value != null)
      b.octets(0x81, value);
    b.finish(start);
    Connection c = connection();
    Answer a = ask(c, b.toByteArray(), controls());
    setResponseControls(a.controls);
    if (a.code != Answer.OK)
      throw fill(a.exception(null), new CompositeName(), this);
    ExtendedResponse r = request.createExtendedResponse(a.id, a.value, 0, a.value == null ? 0 : a.value.length);
    if (r instanceof StartTls)
      ((StartTls) r).set(c);
    return r;
  }

  // --- the schema: which attributes and classes there are ---

  /** The one for an entry */
  private synchronized Schema schema(Name name) throws NamingException
  {
    // Most servers have only one
    if (schema == null)
      {
        String[] where = { "subschemaSubentry" };
        Attribute a = read(name, where).get(where[0]);
        if (a == null)
          {
            LdapCtx root = new LdapCtx(this, "");
            try
              {
                a = root.read(new CompositeName(), where).get(where[0]);
              }
            finally
              {
                root.close();
              }
          }
        if (a == null || a.size() == 0)
          throw fill(new javax.naming.OperationNotSupportedException("The server does not tell its schema"), name, this);
        LdapCtx c = new LdapCtx(this, (String) a.get());
        try
          {
            Results r = c.search(new CompositeName(), Results.ENTRIES, "(objectClass=subschema)",
                                 new SearchControls(SearchControls.OBJECT_SCOPE, 0, 0, Schema.KINDS, false, false));
            schema = Schema.root(r.hasMore() ? r.entry().getAttributes() : new BasicAttributes(true));
            r.close();
          }
        finally
          {
            c.close();
          }
      }
    return schema;
  }

  public DirContext getSchema(Name name) throws NamingException
  {
    return schema(name);
  }

  public DirContext getSchemaClassDefinition(Name name) throws NamingException
  {
    Attribute classes = read(name, new String[] { "objectClass" }).get("objectClass");
    if (classes == null)
      throw fill(new SchemaViolationException("The entry has no objectClass"), name, this);
    return schema(name).classes(classes);
  }

  /** For Attr */
  DirContext definition(String attribute, boolean syntax) throws NamingException
  {
    // (the program may have closed this context already)
    LdapCtx c = new LdapCtx(this, dn);
    try
      {
        c.schema = schema;
        Schema all = schema = c.schema(new CompositeName());
        Schema a = all.attribute(attribute);
        return syntax ? all.syntax(a) : a;
      }
    finally
      {
        c.close();
      }
  }

  // --- the same with strings ---

  /** (Urls has other names) */
  Name name(String s) throws NamingException
  {
    return composite(s);
  }

  public Object lookup(String name) throws NamingException
  {
    return lookup(name(name));
  }

  public Object lookupLink(String name) throws NamingException
  {
    return lookupLink(name(name));
  }

  public void bind(String name, Object obj) throws NamingException
  {
    bind(name(name), obj, null);
  }

  public void bind(String name, Object obj, Attributes attrs) throws NamingException
  {
    bind(name(name), obj, attrs);
  }

  public void rebind(String name, Object obj) throws NamingException
  {
    rebind(name(name), obj, null);
  }

  public void rebind(String name, Object obj, Attributes attrs) throws NamingException
  {
    rebind(name(name), obj, attrs);
  }

  public void unbind(String name) throws NamingException
  {
    unbind(name(name));
  }

  public void rename(String oldName, String newName) throws NamingException
  {
    rename(name(oldName), name(newName));
  }

  public NamingEnumeration list(String name) throws NamingException
  {
    return list(name(name));
  }

  public NamingEnumeration listBindings(String name) throws NamingException
  {
    return listBindings(name(name));
  }

  public void destroySubcontext(String name) throws NamingException
  {
    destroySubcontext(name(name));
  }

  public Context createSubcontext(String name) throws NamingException
  {
    return createSubcontext(name(name), null);
  }

  public DirContext createSubcontext(String name, Attributes attrs) throws NamingException
  {
    return createSubcontext(name(name), attrs);
  }

  public Attributes getAttributes(String name) throws NamingException
  {
    return getAttributes(name(name), null);
  }

  public Attributes getAttributes(String name, String[] attrIds) throws NamingException
  {
    return getAttributes(name(name), attrIds);
  }

  public void modifyAttributes(String name, int op, Attributes attrs) throws NamingException
  {
    modifyAttributes(name(name), op, attrs);
  }

  public void modifyAttributes(String name, ModificationItem[] mods) throws NamingException
  {
    modifyAttributes(name(name), mods);
  }

  public DirContext getSchema(String name) throws NamingException
  {
    return getSchema(name(name));
  }

  public DirContext getSchemaClassDefinition(String name) throws NamingException
  {
    return getSchemaClassDefinition(name(name));
  }

  public NamingEnumeration search(String name, Attributes matching, String[] attrs) throws NamingException
  {
    return search(name(name), matching, attrs);
  }

  public NamingEnumeration search(String name, Attributes matching) throws NamingException
  {
    return search(name(name), matching, null);
  }

  public NamingEnumeration search(String name, String filter, SearchControls cons) throws NamingException
  {
    return search(name(name), filter, cons);
  }

  public NamingEnumeration search(String name, String filter, Object[] args, SearchControls cons)
    throws NamingException
  {
    return search(name(name), filter, args, cons);
  }
}
