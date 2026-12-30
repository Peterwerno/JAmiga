/*
 * LdapSuche.java - looks for people in a directory on the net, such as the
 * address book of a company (javax.naming.directory, LDAP).
 *
 * Java 1.4 source level. Needs a TCP/IP stack (bsdsocket.library).
 *
 *   java LdapSuche <URL> [<part of a name, or a filter> [<user> <password>]]
 *   java LdapSuche ldap://127.0.0.1:3890/o=JAmiga Amiga
 *
 * Without a URL it starts the example AdressServer with the addresses in
 * freunde.txt for itself. ldaps: URLs are encrypted.
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

import java.io.IOException;
import java.net.InetAddress;
import java.net.ServerSocket;
import java.util.Hashtable;
import java.util.Map;
import javax.naming.Context;
import javax.naming.NamingEnumeration;
import javax.naming.NamingException;
import javax.naming.SizeLimitExceededException;
import javax.naming.directory.Attribute;
import javax.naming.directory.Attributes;
import javax.naming.directory.DirContext;
import javax.naming.directory.InitialDirContext;
import javax.naming.directory.SearchControls;
import javax.naming.directory.SearchResult;

public class LdapSuche {
    /** The texts in the language of the user, examples/texte */
    static final Texte T = new Texte("LdapSuche");
    static final String[][] SHOWN = {
        { "cn", T.get("name") }, { "street", T.get("street") }, { "postalCode", T.get("zip") }, { "l", T.get("town") },
        { "telephoneNumber", T.get("phone") }, { "mail", T.get("mail") }
    };

    public static void main(String[] args) {
        String url, what = args.length > 1 ? args[1] : "";
        try {
            url = args.length > 0 ? args[0] : ownServer();
        } catch (IOException e) {
            System.out.println(T.get("error", e.getMessage()));
            return;
        }
        long start = System.currentTimeMillis();
        Hashtable env = new Hashtable();
        env.put(Context.INITIAL_CONTEXT_FACTORY, "com.sun.jndi.ldap.LdapCtxFactory");
        env.put(Context.PROVIDER_URL, url);
        if (args.length > 3) {
            env.put(Context.SECURITY_PRINCIPAL, args[2]);
            env.put(Context.SECURITY_CREDENTIALS, args[3]);
        }
        System.out.println(T.get("searching", url));
        int found = 0;
        try {
            DirContext directory = new InitialDirContext(env);
            try {
                SearchControls how = new SearchControls();
                how.setSearchScope(SearchControls.SUBTREE_SCOPE);
                how.setCountLimit(50);
                String[] names = new String[SHOWN.length];
                for (int i = 0; i < names.length; i++) names[i] = SHOWN[i][0];
                how.setReturningAttributes(names);
                // {0}: whatever is in the name, it cannot change the filter
                NamingEnumeration e = what.startsWith("(") ? directory.search("", what, how)
                    : what.length() == 0 ? directory.search("", "(cn=*)", how)
                    : directory.search("", "(|(cn=*{0}*)(l=*{0}*))", new Object[] { what }, how);
                while (e.hasMore()) {
                    found++;
                    show((SearchResult) e.next());
                }
            } catch (SizeLimitExceededException e) {
                System.out.println("\n" + T.get("more"));
            } finally {
                directory.close();
            }
        } catch (NamingException e) {
            System.out.println(T.get("error", e));
            if (e.getRootCause() != null) System.out.println(T.get("reason", e.getRootCause()));
        }
        System.out.println("\n" + T.get("found", "" + found, "" + (System.currentTimeMillis() - start)));
        // (our own server would go on for ever)
        if (args.length == 0) System.exit(0);
    }

    static void show(SearchResult r) throws NamingException {
        System.out.println();
        Attributes a = r.getAttributes();
        if (a.size() == 0) System.out.println(r.getName());
        for (int i = 0; i < SHOWN.length; i++) {
            Attribute one = a.get(SHOWN[i][0]);
            for (int j = 0; one != null && j < one.size(); j++)
                System.out.println("  " + (SHOWN[i][1] + ":                    ").substring(0, 16) + one.get(j));
        }
    }

    static String ownServer() throws IOException {
        final Map entries = AdressServer.read("freunde.txt");
        // Any free port, only for this Amiga
        final ServerSocket server = new ServerSocket(0, 5, InetAddress.getByName("127.0.0.1"));
        Thread t = new Thread() {
            public void run() {
                try {
                    AdressServer.serve(server, entries);
                } catch (IOException e) {
                    System.out.println(T.get("error", e));
                }
            }
        };
        t.setDaemon(true);
        t.start();
        return "ldap://127.0.0.1:" + server.getLocalPort() + "/" + AdressServer.TOP;
    }
}
