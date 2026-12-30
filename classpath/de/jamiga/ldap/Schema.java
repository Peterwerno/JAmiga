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
import java.util.Iterator;
import java.util.LinkedHashMap;
import javax.naming.Binding;
import javax.naming.CompositeName;
import javax.naming.Context;
import javax.naming.Name;
import javax.naming.NameClassPair;
import javax.naming.NameNotFoundException;
import javax.naming.NameParser;
import javax.naming.NamingEnumeration;
import javax.naming.NamingException;
import javax.naming.OperationNotSupportedException;
import javax.naming.directory.Attribute;
import javax.naming.directory.Attributes;
import javax.naming.directory.BasicAttribute;
import javax.naming.directory.BasicAttributes;
import javax.naming.directory.DirContext;
import javax.naming.directory.ModificationItem;
import javax.naming.directory.SearchControls;
import javax.naming.directory.SearchResult;

/**
 * What a server knows about its attributes and classes, as a tree:
 * "ClassDefinition/person". Only for reading. The definitions (RFC 2252) are
 * taken apart when somebody looks at them.
 */
final class Schema implements DirContext
{
  /** The attributes of the entry with the schema, and their names in the tree */
  static final String[] KINDS = { "objectClasses", "attributeTypes", "ldapSyntaxes", "matchingRules" };
  private static final String[] NAMES = { "ClassDefinition", "AttributeDefinition", "SyntaxDefinition", "MatchingRule" };

  private final String name;
  /** The definitions of the children, or null: they are not needed any more */
  private Attribute raw;
  /** Their names in lower case, with a Schema */
  private final LinkedHashMap children = new LinkedHashMap();
  /** The other names and the numbers */
  private final Hashtable more = new Hashtable();
  private final Attributes attributes;

  private Schema(String name, Attributes attributes)
  {
    this.name = name;
    this.attributes = attributes;
  }

  static Schema root(Attributes entry)
  {
    Schema root = new Schema("", new BasicAttributes(true));
    for (int i = 0; i < KINDS.length; i++)
      {
        Attribute a = entry.get(KINDS[i]);
        if (a == null)
          continue;
        Schema s = new Schema(NAMES[i], new BasicAttributes(true));
        s.raw = a;
        root.children.put(NAMES[i].toLowerCase(java.util.Locale.ENGLISH), s);
      }
    return root;
  }

  private synchronized LinkedHashMap children() throws NamingException
  {
    if (raw != null)
      {
        for (int i = 0; i < raw.size(); i++)
          add(parse(String.valueOf(raw.get(i))));
        raw = null;
      }
    return children;
  }

  private void add(Schema s) throws NamingException
  {
    children.put(s.name.toLowerCase(java.util.Locale.ENGLISH), s);
    Attribute names = s.attributes.get("NAME");
    for (int i = 1; names != null && i < names.size(); i++)
      more.put(((String) names.get(i)).toLowerCase(java.util.Locale.ENGLISH), s);
    more.put(s.attributes.get("NUMERICOID").get(), s);
  }

  // --- taking apart ---

  /** ( 2.5.6.6 NAME 'person' SUP top STRUCTURAL MUST ( sn $ cn ) MAY description ) */
  private static Schema parse(String s) throws NamingException
  {
    ArrayList words = new ArrayList();
    int i = 0, n = s.length();
    while (i < n)
      {
        char c = s.charAt(i);
        int start = i;
        if (c <= ' ' || c == '$')
          i++;
        else if (c == '(' || c == ')')
          words.add(s.substring(i, ++i));
        else if (c == '\'')
          {
            // The end is the ' before a space or bracket
            i++;
            while (i < n && ! (s.charAt(i) == '\'' && (i + 1 >= n || s.charAt(i + 1) == ' ' || s.charAt(i + 1) == ')')))
              i++;
            words.add(s.substring(start, i));
            i++;
          }
        else
          {
            while (i < n && s.charAt(i) > ' ' && "()$'".indexOf(s.charAt(i)) < 0)
              i++;
            words.add(s.substring(start, i));
          }
      }
    if (words.size() < 3 || ! words.get(0).equals("("))
      throw new NamingException("Invalid definition in the schema: " + s);
    Attributes a = new BasicAttributes(true);
    a.put("NUMERICOID", plain((String) words.get(1)));
    int last = words.size() - 1;
    for (i = 2; i < last;)
      {
        String key = (String) words.get(i++);
        Attribute v = new BasicAttribute(key, isList(key));
        if (words.get(i).equals("("))
          {
            for (i++; i < last && ! words.get(i).equals(")"); i++)
              v.add(plain((String) words.get(i)));
            i++;
          }
        else if (isFlag(key) || i >= last)
          v.add("true");
        else
          v.add(plain((String) words.get(i++)));
        a.put(v);
      }
    Attribute names = a.get("NAME");
    return new Schema((String) (names == null || names.size() == 0 ? a.get("NUMERICOID") : names).get(), a);
  }

  private static String plain(String word)
  {
    return word.startsWith("'") ? word.substring(1) : word;
  }

  /** The first name counts */
  private static boolean isList(String key)
  {
    return key.equals("NAME");
  }

  private static boolean isFlag(String key)
  {
    return key.equals("STRUCTURAL") || key.equals("AUXILIARY") || key.equals("ABSTRACT") || key.equals("OBSOLETE")
      || key.equals("SINGLE-VALUE") || key.equals("COLLECTIVE") || key.equals("NO-USER-MODIFICATION");
  }

  // --- for LdapCtx ---

  private Schema child(String s) throws NamingException
  {
    String key = s.toLowerCase(java.util.Locale.ENGLISH);
    Schema c = (Schema) children().get(key);
    if (c == null)
      c = (Schema) more.get(key);
    if (c == null)
      {
        NamingException e = new NameNotFoundException(s);
        e.setRemainingName(new CompositeName().add(s));
        throw e;
      }
    return c;
  }

  /** The definitions of these classes */
  Schema classes(Attribute names) throws NamingException
  {
    Schema all = child(NAMES[0]), result = new Schema(NAMES[0], new BasicAttributes(true));
    for (int i = 0; i < names.size(); i++)
      result.add(all.child((String) names.get(i)));
    return result;
  }

  Schema attribute(String id) throws NamingException
  {
    int option = id.indexOf(';');
    return child(NAMES[1]).child(option < 0 ? id : id.substring(0, option));
  }

  /** It may be that of the attribute above */
  Schema syntax(Schema attribute) throws NamingException
  {
    for (int i = 0; i < 20; i++)
      {
        Attribute a = attribute.attributes.get("SYNTAX");
        if (a != null)
          {
            String s = (String) a.get();
            int length = s.indexOf('{');
            return child(NAMES[2]).child(length < 0 ? s : s.substring(0, length));
          }
        a = attribute.attributes.get("SUP");
        if (a == null)
          break;
        attribute = attribute((String) a.get());
      }
    throw new NameNotFoundException("The syntax of " + attribute.name + " is not known");
  }

  // --- looking ---

  private Schema find(Name n) throws NamingException
  {
    Schema s = this;
    for (int i = 0; i < n.size(); i++)
      if (n.get(i).length() > 0)
        s = s.child(n.get(i));
    return s;
  }

  public Object lookup(Name name) throws NamingException
  {
    return find(name);
  }

  public Object lookupLink(Name name) throws NamingException
  {
    return find(name);
  }

  public Attributes getAttributes(Name name) throws NamingException
  {
    return getAttributes(name, null);
  }

  public Attributes getAttributes(Name name, String[] ids) throws NamingException
  {
    return find(name).some(ids);
  }

  private Attributes some(String[] ids)
  {
    if (ids == null)
      return (Attributes) attributes.clone();
    Attributes a = new BasicAttributes(true);
    for (int i = 0; i < ids.length; i++)
      if (attributes.get(ids[i]) != null)
        a.put(attributes.get(ids[i]));
    return a;
  }

  /** A list that is complete already */
  private static final class All implements NamingEnumeration
  {
    private final Iterator all;

    All(ArrayList list)
    {
      all = list.iterator();
    }

    public boolean hasMore()
    {
      return all.hasNext();
    }

    public Object next()
    {
      return all.next();
    }

    public boolean hasMoreElements()
    {
      return all.hasNext();
    }

    public Object nextElement()
    {
      return all.next();
    }

    public void close()
    {
    }
  }

  public NamingEnumeration list(Name name) throws NamingException
  {
    ArrayList l = new ArrayList();
    for (Iterator i = find(name).children().values().iterator(); i.hasNext();)
      l.add(new NameClassPair(((Schema) i.next()).name, Schema.class.getName()));
    return new All(l);
  }

  public NamingEnumeration listBindings(Name name) throws NamingException
  {
    ArrayList l = new ArrayList();
    for (Iterator i = find(name).children().values().iterator(); i.hasNext();)
      {
        Schema s = (Schema) i.next();
        l.add(new Binding(s.name, s));
      }
    return new All(l);
  }

  private void search(ArrayList found, String path, Filter filter, SearchControls cons, int depth) throws NamingException
  {
    int scope = cons.getSearchScope();
    if ((depth > 0 || scope != SearchControls.ONELEVEL_SCOPE) && filter.matches(attributes))
      found.add(new SearchResult(path, cons.getReturningObjFlag() ? this : null, some(cons.getReturningAttributes())));
    if (scope == SearchControls.OBJECT_SCOPE || depth > 0 && scope == SearchControls.ONELEVEL_SCOPE)
      return;
    for (Iterator i = children().values().iterator(); i.hasNext();)
      {
        Schema s = (Schema) i.next();
        s.search(found, path.length() == 0 ? s.name : path + "/" + s.name, filter, cons, depth + 1);
      }
  }

  public NamingEnumeration search(Name name, String filter, SearchControls cons) throws NamingException
  {
    ArrayList found = new ArrayList();
    find(name).search(found, "", Filter.parse(filter), cons == null ? new SearchControls() : cons, 0);
    return new All(found);
  }

  public NamingEnumeration search(Name name, String filter, Object[] args, SearchControls cons) throws NamingException
  {
    return search(name, Filter.format(filter, args), cons);
  }

  public NamingEnumeration search(Name name, Attributes matching, String[] ids) throws NamingException
  {
    SearchControls cons = new SearchControls();
    cons.setReturningAttributes(ids);
    // (these entries have no objectClass)
    return search(name, matching == null || matching.size() == 0 ? "(NUMERICOID=*)" : Filter.of(matching), cons);
  }

  public NamingEnumeration search(Name name, Attributes matching) throws NamingException
  {
    return search(name, matching, null);
  }

  public String getNameInNamespace()
  {
    return name;
  }

  public String toString()
  {
    return name;
  }

  // --- names ---

  private static final NameParser PARSER = new NameParser()
  {
    public Name parse(String s) throws NamingException
    {
      return new CompositeName(s);
    }
  };

  public NameParser getNameParser(Name name)
  {
    return PARSER;
  }

  public NameParser getNameParser(String name)
  {
    return PARSER;
  }

  public Name composeName(Name name, Name prefix) throws NamingException
  {
    return ((Name) prefix.clone()).addAll(name);
  }

  public String composeName(String name, String prefix) throws NamingException
  {
    return composeName(new CompositeName(name), new CompositeName(prefix)).toString();
  }

  // --- what is not possible ---

  private static NamingException readOnly()
  {
    return new OperationNotSupportedException("The schema cannot be changed");
  }

  public void bind(Name name, Object obj) throws NamingException
  {
    throw readOnly();
  }

  public void bind(Name name, Object obj, Attributes attrs) throws NamingException
  {
    throw readOnly();
  }

  public void rebind(Name name, Object obj) throws NamingException
  {
    throw readOnly();
  }

  public void rebind(Name name, Object obj, Attributes attrs) throws NamingException
  {
    throw readOnly();
  }

  public void unbind(Name name) throws NamingException
  {
    throw readOnly();
  }

  public void rename(Name oldName, Name newName) throws NamingException
  {
    throw readOnly();
  }

  public void destroySubcontext(Name name) throws NamingException
  {
    throw readOnly();
  }

  public Context createSubcontext(Name name) throws NamingException
  {
    throw readOnly();
  }

  public DirContext createSubcontext(Name name, Attributes attrs) throws NamingException
  {
    throw readOnly();
  }

  public void modifyAttributes(Name name, int op, Attributes attrs) throws NamingException
  {
    throw readOnly();
  }

  public void modifyAttributes(Name name, ModificationItem[] mods) throws NamingException
  {
    throw readOnly();
  }

  public DirContext getSchema(Name name) throws NamingException
  {
    throw new OperationNotSupportedException();
  }

  public DirContext getSchemaClassDefinition(Name name) throws NamingException
  {
    throw new OperationNotSupportedException();
  }

  public Object addToEnvironment(String propName, Object propVal)
  {
    return null;
  }

  public Object removeFromEnvironment(String propName)
  {
    return null;
  }

  public Hashtable getEnvironment()
  {
    return new Hashtable();
  }

  public void close()
  {
  }

  // --- the same with strings ---

  public Object lookup(String name) throws NamingException
  {
    return find(new CompositeName(name));
  }

  public Object lookupLink(String name) throws NamingException
  {
    return find(new CompositeName(name));
  }

  public Attributes getAttributes(String name) throws NamingException
  {
    return getAttributes(new CompositeName(name), null);
  }

  public Attributes getAttributes(String name, String[] ids) throws NamingException
  {
    return getAttributes(new CompositeName(name), ids);
  }

  public NamingEnumeration list(String name) throws NamingException
  {
    return list(new CompositeName(name));
  }

  public NamingEnumeration listBindings(String name) throws NamingException
  {
    return listBindings(new CompositeName(name));
  }

  public NamingEnumeration search(String name, Attributes matching, String[] ids) throws NamingException
  {
    return search(new CompositeName(name), matching, ids);
  }

  public NamingEnumeration search(String name, Attributes matching) throws NamingException
  {
    return search(new CompositeName(name), matching, null);
  }

  public NamingEnumeration search(String name, String filter, SearchControls cons) throws NamingException
  {
    return search(new CompositeName(name), filter, cons);
  }

  public NamingEnumeration search(String name, String filter, Object[] args, SearchControls cons)
    throws NamingException
  {
    return search(new CompositeName(name), filter, args, cons);
  }

  public void bind(String name, Object obj) throws NamingException
  {
    throw readOnly();
  }

  public void bind(String name, Object obj, Attributes attrs) throws NamingException
  {
    throw readOnly();
  }

  public void rebind(String name, Object obj) throws NamingException
  {
    throw readOnly();
  }

  public void rebind(String name, Object obj, Attributes attrs) throws NamingException
  {
    throw readOnly();
  }

  public void unbind(String name) throws NamingException
  {
    throw readOnly();
  }

  public void rename(String oldName, String newName) throws NamingException
  {
    throw readOnly();
  }

  public void destroySubcontext(String name) throws NamingException
  {
    throw readOnly();
  }

  public Context createSubcontext(String name) throws NamingException
  {
    throw readOnly();
  }

  public DirContext createSubcontext(String name, Attributes attrs) throws NamingException
  {
    throw readOnly();
  }

  public void modifyAttributes(String name, int op, Attributes attrs) throws NamingException
  {
    throw readOnly();
  }

  public void modifyAttributes(String name, ModificationItem[] mods) throws NamingException
  {
    throw readOnly();
  }

  public DirContext getSchema(String name) throws NamingException
  {
    throw new OperationNotSupportedException();
  }

  public DirContext getSchemaClassDefinition(String name) throws NamingException
  {
    throw new OperationNotSupportedException();
  }
}
