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

package javax.naming.ldap;

import java.util.Hashtable;
import javax.naming.Context;
import javax.naming.NamingException;
import javax.naming.NotContextException;
import javax.naming.directory.InitialDirContext;

/** Where a program begins that needs what only LDAP 3 has */
public class InitialLdapContext extends InitialDirContext implements LdapContext
{
  public InitialLdapContext() throws NamingException
  {
    super(null);
  }

  public InitialLdapContext(Hashtable environment, Control[] connCtls) throws NamingException
  {
    super(true);
    Hashtable env = environment == null ? new Hashtable() : (Hashtable) environment.clone();
    if (connCtls != null)
      env.put("java.naming.ldap.control.connect", connCtls.clone());
    // The provider has to be one for LDAP 3
    env.put("java.naming.ldap.version", "3");
    init(env);
  }

  private LdapContext ldap() throws NamingException
  {
    Context c = getDefaultInitCtx();
    if (! (c instanceof LdapContext))
      throw new NotContextException("Not an instance of LdapContext");
    return (LdapContext) c;
  }

  public ExtendedResponse extendedOperation(ExtendedRequest request) throws NamingException
  {
    return ldap().extendedOperation(request);
  }

  public LdapContext newInstance(Control[] reqCtls) throws NamingException
  {
    return ldap().newInstance(reqCtls);
  }

  public void reconnect(Control[] connCtls) throws NamingException
  {
    ldap().reconnect(connCtls);
  }

  public Control[] getConnectControls() throws NamingException
  {
    return ldap().getConnectControls();
  }

  public void setRequestControls(Control[] requestControls) throws NamingException
  {
    ldap().setRequestControls(requestControls);
  }

  public Control[] getRequestControls() throws NamingException
  {
    return ldap().getRequestControls();
  }

  public Control[] getResponseControls() throws NamingException
  {
    return ldap().getResponseControls();
  }
}
