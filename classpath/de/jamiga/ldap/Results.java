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
import java.util.NoSuchElementException;
import java.util.StringTokenizer;
import javax.naming.Binding;
import javax.naming.CommunicationException;
import javax.naming.CompositeName;
import javax.naming.Context;
import javax.naming.Name;
import javax.naming.NameClassPair;
import javax.naming.NamingEnumeration;
import javax.naming.NamingException;
import javax.naming.PartialResultException;
import javax.naming.directory.Attribute;
import javax.naming.directory.Attributes;
import javax.naming.directory.BasicAttributes;
import javax.naming.directory.SearchControls;
import javax.naming.directory.SearchResult;
import javax.naming.ldap.Control;
import javax.naming.ldap.HasControls;

/** The entries that a search finds. Each is fetched when the program wants it. */
final class Results implements NamingEnumeration
{
  /** What the program gets: SearchResult, NameClassPair or Binding */
  static final int ENTRIES = 0, NAMES = 1, BINDINGS = 2;

  /** The context of the program */
  private final LdapCtx asker;
  /** One like it, which has the connection as long as the program reads */
  private final LdapCtx ctx;
  private final int kind;
  private final String filter;
  private final SearchControls cons;
  private final String base;
  private final Name name;
  private Dn parsedBase;
  private final String[] binary;

  private Connection connection;
  private Connection.Request request;
  private Ber first;
  private Object next;
  /** All has come from this server */
  private boolean finished;
  private NamingException problem;
  /** Lists of URLs of other servers: each list is for one part */
  private final ArrayList referrals = new ArrayList();
  /** What one of these servers finds */
  private Results other;

  /** The parts that are left over from the context of a referral */
  private LdapReferral others;

  Results(LdapCtx asker, String base, Name name, int kind, String filter, SearchControls cons) throws NamingException
  {
    this.asker = asker;
    // First, as it can log in again only while nobody else uses the connection
    connection = asker.connection();
    ctx = new LdapCtx(asker, asker.getNameInNamespace());
    others = asker.others;
    this.base = base;
    this.name = name;
    this.kind = kind;
    this.filter = filter;
    this.cons = cons;
    String list = (String) asker.environment().get("java.naming.ldap.attributes.binary");
    StringTokenizer t = new StringTokenizer(list == null ? "" : list.toLowerCase(java.util.Locale.ENGLISH));
    binary = new String[t.countTokens()];
    for (int i = 0; i < binary.length; i++)
      binary[i] = t.nextToken();

    boolean ok = false;
    try
      {
        String[] ids = cons.getReturningAttributes();
        if (cons.getReturningObjFlag() && ids != null)
          ids = Stored.with(ids);
        ctx.share(connection);
        request = connection.send(asker.searchRequest(base, filter, cons, ids), asker.controls());
        // The usual errors belong to the call of search()
        first = connection.answer(request);
        if (first.peek() == 0x65)
          {
            finish(first);
            if (problem != null)
              throw problem;
            first = null;
          }
        ok = true;
      }
    catch (IOException e)
      {
        throw Connection.because(new CommunicationException(e.getMessage()), e);
      }
    finally
      {
        if (! ok)
          close();
      }
  }

  // --- the messages ---

  /** Reads until there is an entry or the end */
  private void fetch() throws NamingException
  {
    while (next == null)
      {
        if (other != null)
          {
            if (other.hasMore())
              {
                next = other.next;
                other.next = null;
                return;
              }
            other.close();
            other = null;
          }
        if (! finished)
          {
            try
              {
                Ber m = first != null ? first : connection.answer(request);
                first = null;
                switch (m.peek())
                  {
                  case 0x64:
                    next = entry(m);
                    break;
                  case 0x73:
                    ArrayList urls = new ArrayList();
                    for (Ber b = m.open(); b.more();)
                      urls.add(b.string());
                    if (! urls.isEmpty())
                      referrals.add(urls);
                    break;
                  case 0x65:
                    finish(m);
                    break;
                  }
              }
            catch (IOException e)
              {
                throw Connection.because(new CommunicationException(e.getMessage()), e);
              }
            continue;
          }
        if (problem != null)
          {
            NamingException e = problem;
            problem = null;
            throw e;
          }
        if (referrals.isEmpty() && others == null)
          return;
        int what = asker.referrals();
        if (what == LdapCtx.FOLLOW)
          {
            if (referrals.isEmpty())
              return;
            LdapReferral r = new LdapReferral(asker, "Continuation Reference", (ArrayList) referrals.remove(0), base);
            LdapCtx c = asker.follow(r);
            try
              {
                other = new Results(c, c.full(name), name, kind, filter, cons);
              }
            finally
              {
                c.close();
              }
            continue;
          }
        ArrayList all = new ArrayList(referrals);
        referrals.clear();
        if (what == LdapCtx.IGNORE)
          throw new PartialResultException("Unprocessed Continuation Reference(s)");
        LdapReferral rest = others;
        others = null;
        throw new LdapReferral(asker, "Continuation Reference", all, base, rest);
      }
  }

  /** SearchResultDone */
  private void finish(Ber m) throws NamingException, IOException
  {
    finished = true;
    Answer a = new Answer(m);
    asker.setResponseControls(a.controls);
    if (a.code == Answer.REFERRAL && a.referrals != null && asker.referrals() == LdapCtx.FOLLOW)
      referrals.add(a.referrals);
    else if (a.code == Answer.REFERRAL && a.referrals != null && asker.referrals() == LdapCtx.THROW)
      problem = new LdapReferral(asker, a, base);
    else if (a.code == Answer.REFERRAL)
      problem = new PartialResultException(a.message());
    else if (a.code != Answer.OK)
      problem = a.exception(name);
  }

  // --- the entries ---

  private boolean isBinary(String id)
  {
    String s = id.toLowerCase(java.util.Locale.ENGLISH);
    int option = s.indexOf(';');
    if (option >= 0)
      {
        if (s.indexOf(";binary", option) >= 0)
          return true;
        s = s.substring(0, option);
      }
    for (int i = 0; i < binary.length; i++)
      if (binary[i].equals(s))
        return true;
    return Attr.isBinary(s);
  }

  private Object entry(Ber m) throws IOException, NamingException
  {
    Ber b = m.open();
    String dn = b.string();
    Attributes attrs = new BasicAttributes(true);
    for (Ber list = b.open(Ber.SEQUENCE); list.more();)
      {
        Ber one = list.open(Ber.SEQUENCE);
        Attr a = new Attr(one.string(), asker);
        boolean bytes = isBinary(a.getID());
        for (Ber values = one.open(Ber.SET); values.more();)
          a.append(bytes ? (Object) values.octets(Ber.OCTETS) : values.string());
        attrs.put(a);
      }
    Control[] controls = ctx.made(Answer.controls(m));

    String relative = relative(dn);
    String shown = relative;
    if (relative == null)
      shown = LdapUrl.server(connection.secure, connection.host, connection.port) + LdapUrl.encode(dn);
    // As a composite name, which has only one component
    if (relative != null
        && (shown.indexOf('/') >= 0 || shown.indexOf('\\') >= 0 || shown.indexOf('"') >= 0 || shown.indexOf('\'') >= 0))
      shown = new CompositeName().add(shown).toString();

    NameClassPair result;
    Attribute stored = attrs.get("javaClassName");
    String className = stored == null || stored.size() == 0 ? null : (String) stored.get();
    if (kind == NAMES)
      result = new NameClassPair(shown, className != null ? className : "javax.naming.directory.DirContext", relative != null);
    else
      {
        Object o = null;
        if (kind == BINDINGS || cons.getReturningObjFlag())
          {
            o = Stored.decode(attrs, ctx);
            Name n = new CompositeName();
            if (relative == null || relative.length() > 0)
              n.add(relative == null ? shown : relative);
            o = ctx.object(o != null ? o : new LdapCtx(ctx, dn), n, attrs);
            Stored.remove(attrs, cons.getReturningAttributes());
          }
        if (kind == BINDINGS)
          result = new Binding(shown, o, relative != null);
        else if (controls != null)
          result = new Controlled(shown, o, attrs, relative != null, controls);
        else
          result = new SearchResult(shown, o, attrs, relative != null);
      }
    result.setNameInNamespace(dn);
    return result;
  }

  /** The name as seen from the start of the search, or null: it is elsewhere */
  private String relative(String dn) throws NamingException
  {
    if (kind != ENTRIES)
      return Dn.first(dn);
    if (asker.isElsewhere())
      return null;
    if (base.length() == 0 || dn.equals(base))
      return base.length() == 0 ? dn : "";
    int comma = dn.length() - base.length() - 1;
    if (comma > 0 && dn.charAt(comma) == ',' && dn.indexOf('\\') < 0 && dn.indexOf('"') < 0 && dn.endsWith(base))
      return dn.substring(0, comma);
    if (parsedBase == null)
      parsedBase = new Dn(base);
    Dn all = new Dn(dn);
    return all.startsWith(parsedBase) ? all.getSuffix(parsedBase.size()).toString() : null;
  }

  private static final class Controlled extends SearchResult implements HasControls
  {
    private final Control[] controls;

    Controlled(String name, Object obj, Attributes attrs, boolean relative, Control[] controls)
    {
      super(name, obj, attrs, relative);
      this.controls = controls;
    }

    public Control[] getControls()
    {
      return controls;
    }
  }

  // --- for the program ---

  public boolean hasMore() throws NamingException
  {
    if (next == null && connection != null)
      {
        boolean ok = false;
        try
          {
            fetch();
            ok = next != null;
          }
        catch (NamingException e)
          {
            throw LdapCtx.fill(e, name, asker);
          }
        finally
          {
            if (! ok)
              close();
          }
      }
    return next != null;
  }

  public Object next() throws NamingException
  {
    if (! hasMore())
      throw new NoSuchElementException();
    Object o = next;
    next = null;
    return o;
  }

  SearchResult entry() throws NamingException
  {
    return (SearchResult) next();
  }

  public boolean hasMoreElements()
  {
    try
      {
        return hasMore();
      }
    catch (NamingException e)
      {
        return false;
      }
  }

  public Object nextElement()
  {
    try
      {
        return next();
      }
    catch (NamingException e)
      {
        throw new NoSuchElementException(e.toString());
      }
  }

  public void close() throws NamingException
  {
    if (other != null)
      other.close();
    other = null;
    next = null;
    if (request != null)
      {
        if (finished)
          connection.forget(request);
        else
          connection.abandon(request);
        request = null;
      }
    connection = null;
    ctx.close();
  }
}
