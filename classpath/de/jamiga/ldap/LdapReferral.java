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

import java.util.ArrayList;
import java.util.Hashtable;
import javax.naming.Context;
import javax.naming.NamingException;
import javax.naming.ldap.Control;
import javax.naming.ldap.LdapReferralException;

/** "Ask another server": the program decides if it does */
final class LdapReferral extends LdapReferralException
{
  private static final long serialVersionUID = 627059076356906399L;

  private final transient LdapCtx ctx;
  /** Each element is a list of URLs, one of which is enough */
  private final transient ArrayList all;
  private transient int now;
  /** The operation was for this entry */
  private final String name;

  private LdapReferral(LdapCtx ctx, String text, String name)
  {
    super(text);
    this.ctx = ctx;
    this.name = name;
    all = new ArrayList();
  }

  LdapReferral(LdapCtx ctx, Answer a, String name)
  {
    this(ctx, a.message(), name);
    all.add(a.referrals == null ? new ArrayList() : a.referrals);
  }

  LdapReferral(LdapCtx ctx, String text, ArrayList urls, String name)
  {
    this(ctx, text, name);
    all.add(urls);
  }

  /** The last parameter: those that were left over before, or null */
  LdapReferral(LdapCtx ctx, String text, ArrayList lists, String name, LdapReferral rest)
  {
    this(ctx, text, name);
    all.addAll(lists);
    if (rest != null)
      all.addAll(rest.all.subList(rest.now, rest.all.size()));
  }

  public Object getReferralInfo()
  {
    if (now >= all.size() || ((ArrayList) all.get(now)).isEmpty())
      return null;
    return ((ArrayList) all.get(now)).get(0);
  }

  public boolean skipReferral()
  {
    if (now < all.size())
      now++;
    return now < all.size();
  }

  /** getReferralContext() does not go on by itself */
  public void retryReferral()
  {
  }

  public Context getReferralContext() throws NamingException
  {
    return getReferralContext(ctx.environment(), null);
  }

  public Context getReferralContext(Hashtable env) throws NamingException
  {
    return getReferralContext(env, null);
  }

  public Context getReferralContext(Hashtable env, Control[] reqCtls) throws NamingException
  {
    return context(env, reqCtls);
  }

  LdapCtx context(Hashtable env, Control[] controls) throws NamingException
  {
    NamingException problem = null;
    ArrayList urls = now < all.size() ? (ArrayList) all.get(now) : new ArrayList();
    for (int i = 0; i < urls.size(); i++)
      {
        try
          {
            LdapCtx c = LdapCtx.forReferral(ctx, env, (String) urls.get(i), name, controls);
            if (now + 1 < all.size())
              {
                c.others = new LdapReferral(ctx, getMessage(), new ArrayList(), name, this);
                c.others.now = 1;
              }
            return c;
          }
        catch (NamingException e)
          {
            problem = e;
          }
      }
    throw problem != null ? problem : new NamingException("No other server is known");
  }
}
