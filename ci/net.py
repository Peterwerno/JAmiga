#!/usr/bin/env python3
"""Corrects java.net of GNU Classpath 0.12 for JAmiga.

The natives of java.net are in de.jamiga.io.Net (java-net/), so InetAddress
and NetworkInterface call that class, and PlainSocketImpl,
PlainDatagramSocketImpl and the handler for "http:" are JAmiga's own
(classpath/gnu/java/net). The rest is about errors in 0.12, see below.

Usage: ci/net.py <classpath-0.12 source dir> <classpath-0.92 source dir>
"""
import os
import re
import shutil
import sys

CP = sys.argv[1]


def patch(name, reps):
    path = os.path.join(CP, name)
    with open(path, encoding="latin-1") as f:
        s = f.read()
    for old, new in reps:
        assert old in s, (name, old)
        s = s.replace(old, new, 1)
    with open(path, "w", encoding="latin-1") as f:
        f.write(s)


def cut(name, start, end, new):
    """Replaces everything from start up to (not including) end"""
    path = os.path.join(CP, name)
    with open(path, encoding="latin-1") as f:
        s = f.read()
    i = s.index(start)
    j = s.index(end, i)
    with open(path, "w", encoding="latin-1") as f:
        f.write(s[:i] + new + s[j:])


def drop_native(name, method, new=""):
    """Replaces the declaration of a native method"""
    path = os.path.join(CP, name)
    with open(path, encoding="latin-1") as f:
        s = f.read()
    s, n = re.subn(r"  private static native [^;(]*\b" + method + r"\([^)]*\)[^;]*;\n", lambda m: new, s)
    assert n == 1, (name, method)
    with open(path, "w", encoding="latin-1") as f:
        f.write(s)


for own in ("PlainSocketImpl.java", "PlainDatagramSocketImpl.java", "protocol/http/Connection.java"):
    os.remove(os.path.join(CP, "gnu/java/net", own))

# --- InetAddress ---
# The class loaded the library in its static initializer, although a program
# may only want an address for a file: URL. Numbers ("127.0.0.1") went to
# the name server. toString() prints no name if none is known, as the JDK.
N = "java/net/InetAddress.java"
patch(N, [
    ("""    // load the shared library needed for name resolution
    if (Configuration.INIT_LOAD_LIBRARY)
      System.loadLibrary("javanet");
""", ""),
    ("	hostName = getHostByAddr(addr);\n", "	hostName = de.jamiga.io.Net.getHostByAddr(addr);\n"),
    ("    String host = (hostName != null) ? hostName : addr;\n", "    String host = (hostName != null) ? hostName : \"\";\n"),
    ("    if (hostname == null)\n", "    if (hostname == null || hostname.length() == 0)\n"),
    ("    // Check the cache for this host before doing a lookup\n", """    byte[] number = aton(hostname);
    if (number != null)
      return new InetAddress[] { new Inet4Address(number, null) };

    // Check the cache for this host before doing a lookup
"""),
    ("    byte[][] iplist = getHostByName(hostname);\n", "    byte[][] iplist = de.jamiga.io.Net.getHostByName(hostname);\n"),
    ("	byte[] tmp = lookupInaddrAny();\n	inaddr_any = new Inet4Address(tmp, null);\n",
     "	inaddr_any = ANY_IF;\n"),
    ("""    String hostname = getLocalHostname();
    return getByName(hostname);
""", """    return de.jamiga.io.Net.getLocalHost();
"""),
    # bytes have a sign: 0xAC was never equal
    ("addr[0] == 0xAC && (addr[1] & 0xF0) == 0x01", "(addr[0] & 0xFF) == 0xAC && (addr[1] & 0xF0) == 0x10"),
    ("addr[0] == 0xC0 && addr[1] == 0xA8", "(addr[0] & 0xFF) == 0xC0 && (addr[1] & 0xFF) == 0xA8"),
    ("addr[0] == 0xE0 && addr[1] == 0x00", "(addr[0] & 0xFF) == 0xE0 && addr[1] == 0x00"),
])
cut(N, "    try\n      {\n        ANY_IF = getInaddrAny();", "  }\n\n  /**\n   * The Serialized", """    byte[] any = { 0, 0, 0, 0 };
    ANY_IF = inaddr_any = new Inet4Address(any, "0.0.0.0");
    byte[] ip_localhost = { 127, 0, 0, 1 };
    LOCALHOST = new Inet4Address(ip_localhost, "localhost");
""")
for m in ("getLocalHostname", "lookupInaddrAny", "getHostByAddr", "getHostByName"):
    drop_native(N, m)
patch("java/net/Inet4Address.java", [
    ("addr[0] == 0xAC && (addr[1] & 0xF0) == 0x01", "(addr[0] & 0xFF) == 0xAC && (addr[1] & 0xF0) == 0x10"),
    ("addr[0] == 0xC0 && addr[1] == 0xA8", "(addr[0] & 0xFF) == 0xC0 && (addr[1] & 0xFF) == 0xA8"),
    ("(addr[0] == 0xE0)", "((addr[0] & 0xFF) == 0xE0)"),
])
cut("java/net/Inet4Address.java", "    // XXX: This seems to not exist with IPv4 addresses\n    return false;", "  }",
    "    return (addr[0] & 0xFF) == 169 && (addr[1] & 0xFF) == 254;\n")
# getAddress() handed out the array of the object itself
patch("java/net/Inet4Address.java", [("    return addr;\n", "    return (byte[]) addr.clone();\n")])

# --- InetSocketAddress ---
# Every new one asked the name server for the name of its address, so each
# connect() and accept() could wait for a minute.
patch("java/net/InetSocketAddress.java", [
    ("    this.hostname = addr.getHostName();\n", ""),
    ("    return hostname;\n", "    return hostname != null ? hostname : addr.getHostName();\n"),
    ("    return port + addr.hashCode();\n", "    return port + (addr != null ? addr.hashCode() : hostname.hashCode());\n"),
    ("(addr == null ? hostname : addr.getHostName())", "(addr == null ? hostname : addr.toString())"),
])

# --- URL, URI ---
# The message of the JDK. normalize(), resolve() and parts of the host were
# not finished in URI, 0.92 has them.
for i in range(2):
    patch("java/net/URL.java", [("\"Protocol handler not found: \"", "\"unknown protocol: \"")])
shutil.copy(os.path.join(sys.argv[2], "java/net/URI.java"), os.path.join(CP, "java/net/URI.java"))
p = os.path.join(CP, "java/net/URI.java")
s = open(p, encoding="latin-1").read()
old = "    Matcher matcher = URI_PATTERN.matcher(str);\n"
assert s.count(old) == 1
# Its regular expression takes characters that no URI may have
s = s.replace(old, """    for (int i = 0; i < str.length(); i++)
      {
        char c = str.charAt(i);
        if (c <= ' ' || c == 0x7f || "\\"<>\\\\^`{|}".indexOf(c) >= 0)
          throw new URISyntaxException(str, "Illegal character", i);
      }
""" + old)
s = s.replace("	if ((legalCharacters.indexOf(c) == -1)", "	if ((legalCharacters.indexOf(c) == -1 || c == '%')")
# and it lost characters that are not ASCII when it decoded %xx
start = s.index("    byte[] buf = new byte[str.length()];\n")
end = s.index("  }\n\n  /**", start)
s = s[:start] + """    int i = str.indexOf('%');
    if (i < 0)
      return str;
    StringBuffer sb = new StringBuffer();
    byte[] buf = new byte[str.length() / 3];
    int last = 0;
    for (; i >= 0; i = str.indexOf('%', last))
      {
        sb.append(str.substring(last, i));
        int n = 0;
        for (; i < str.length() && str.charAt(i) == '%'; i += 3)
          {
            int hi = i + 2 < str.length() ? Character.digit(str.charAt(i + 1), 16) : -1;
            int lo = hi < 0 ? -1 : Character.digit(str.charAt(i + 2), 16);
            if (lo < 0)
              throw new URISyntaxException(str, "Malformed escape pair", i);
            buf[n++] = (byte) (hi * 16 + lo);
          }
        try
          {
            sb.append(new String(buf, 0, n, "utf-8"));
          }
        catch (Throwable e)
          {
            sb.append(new String(buf, 0, 0, n));
          }
        last = i;
      }
    return sb.append(str.substring(last)).toString();
""" + s[end:]
open(p, "w", encoding="latin-1").write(s)

# --- NetworkInterface ---
# The stacks have no common way to list their interfaces: the loopback and
# the one with the address of the computer.
patch("java/net/NetworkInterface.java", [
    ("""      if (Configuration.INIT_LOAD_LIBRARY)
	System.loadLibrary("javanet");
""", ""),
    ("    throw new SocketException(\"no network interface is bound to such an IP address\");", "    return null;"),
])
drop_native("java/net/NetworkInterface.java", "getRealNetworkInterfaces", """  private static Vector getRealNetworkInterfaces()
    throws SocketException
  {
    Vector v = new Vector(2);
    int address = de.jamiga.io.Net.getLocalAddress();
    if (address != 0)
      v.add(new NetworkInterface("net0", de.jamiga.io.Net.toAddress(address)));
    v.add(new NetworkInterface("lo0", InetAddress.LOCALHOST));
    return v;
  }
""")

# --- Socket ---
# close() took the implementation away, so most methods of a closed socket
# ended in a NullPointerException, and isConnected() made a socket. The one
# from accept() did not know its own port.
patch("java/net/Socket.java", [
    ("  private boolean bound;\n", "  boolean bound;\n\n  private boolean closed;\n"),
    ("""    getImpl().close();
    impl = null;
    bound = false;
""", """    closed = true;
    if (implCreated)
      impl.close();
"""),
    ("    return impl == null;\n", "    return closed;\n"),
])
cut("java/net/Socket.java", "    try\n      {\n	if (getImpl() == null)\n	  return false;\n", "  }\n\n  /**",
    "    return impl.getInetAddress() != null;\n")
# --- ServerSocket ---
# The same; and a server that is started again gets its port at once.
patch("java/net/ServerSocket.java", [
    ("    if (! (endpoint instanceof InetSocketAddress))\n", "    if (endpoint == null)\n      endpoint = new InetSocketAddress(InetAddress.ANY_IF, 0);\n    if (! (endpoint instanceof InetSocketAddress))\n"),
    ("  private boolean bound;\n", "  private boolean bound;\n\n  private boolean closed;\n"),
    ("      impl = new PlainSocketImpl();\n\n    impl.create(true);\n",
     "      impl = new PlainSocketImpl();\n\n    impl.create(true);\n    impl.setOption(SocketOptions.SO_REUSEADDR, Boolean.TRUE);\n"),
    ("    impl.close();\n    impl = null;\n    bound = false;\n", "    closed = true;\n    impl.close();\n"),
    ("    return impl == null;\n", "    return closed;\n"),
    ("    socket.implCreated = true;\n", "    socket.implCreated = true;\n    socket.bound = true;\n"),
    ("    // The Sun spec says", "    if (! isBound())\n      throw new SocketException(\"Socket is not bound yet\");\n\n    // The Sun spec says"),
])
# --- DatagramSocket ---
# A connected socket takes packets from that address only, and packets
# without an address go there. A packet could not be used to receive a
# longer one than the last.
patch("java/net/DatagramSocket.java", [
    ("    if (! (address instanceof InetSocketAddress))\n      throw new IllegalArgumentException(\"unsupported", "    if (address == null)\n      address = new InetSocketAddress(InetAddress.ANY_IF, 0);\n    if (! (address instanceof InetSocketAddress))\n      throw new IllegalArgumentException(\"unsupported"),
    ("""    getImpl().receive(p);
""", """    int length = p.length;
    int max = p.maxlen;
    boolean done = false;
    try
      {
	do
	  {
	    p.length = max;
	    getImpl().receive(p);
	  }
	while (isConnected()
	       && ! (remotePort == p.getPort() && remoteAddress.equals(p.getAddress())));
	done = true;
      }
    finally
      {
	p.maxlen = max;
	if (! done)
	  p.length = length;
      }
"""),
    ("	    && (remoteAddress != p.getAddress() || remotePort != p.getPort()))\n",
     "	    && (! remoteAddress.equals(p.getAddress()) || remotePort != p.getPort()))\n"),
    ("""	  throw new IllegalArgumentException
	    ("DatagramPacket address does not match remote address");
""", """	  throw new IllegalArgumentException
	    ("DatagramPacket address does not match remote address");
	if (p.getAddress() == null)
	  {
	    p.setAddress(remoteAddress);
	    p.setPort(remotePort);
	  }
"""),
    # the socket is made when it is first needed: not to close it
    ("	getImpl().close();\n      }\n    catch (SocketException e)\n      {\n	// Ignore this case, just close the socket in finally clause.\n      }\n",
     "	if (implCreated)\n	  impl.close();\n      }\n"),
])
patch("java/net/DatagramPacket.java", [
    # (a packet for a connected socket has no port)
    ("  public SocketAddress getSocketAddress()\n  {\n",
     "  public SocketAddress getSocketAddress()\n  {\n    if (address == null)\n      return null;\n"),
])
for name in ("Socket", "ServerSocket", "DatagramSocket", "MulticastSocket"):
    path = os.path.join(CP, "java/net", name + ".java")
    with open(path, encoding="latin-1") as f:
        s = f.read()
    s = s.replace('"socket is closed"', '"Socket is closed"').replace('"ServerSocket is closed"', '"Socket is closed"')
    s = s.replace('new IOException("not connected")', 'new SocketException("Socket is not connected")')
    with open(path, "w", encoding="latin-1") as f:
        f.write(s)

# --- Sockets of channels (classpath/gnu/java/nio) ---
# The channels do not use the sockets for their work
for name, count in (("Socket", 1), ("ServerSocket", 1), ("DatagramSocket", 2)):
    path = os.path.join(CP, "java/net", name + ".java")
    with open(path, encoding="latin-1") as f:
        s = f.read()
    s, n = re.subn(r"! getChannel\(\)\.isBlocking\(\)\s*&& ! \(\(\w+\) get(Channel|Impl)\(\)\)\.isInChannelOperation\(\)\)",
                   "! getChannel().isBlocking())", s)
    assert n == count, name
    s = s.replace("import gnu.java.nio.DatagramChannelImpl;\n", "")
    with open(path, "w", encoding="latin-1") as f:
        f.write(s)

# File URLs with the names of the Amiga: "SYS:a/b.html" is absolute without a
# "/" in front, and what is relative to "SYS:a.html" begins with "SYS:"
patch("java/net/URLStreamHandler.java", [
    ("""    if (file == null || file.length() == 0
        || (start < end && spec.charAt(start) == '/'))
""", """    boolean amiga = url.getProtocol().equals("file");
    int volume = amiga && start < end ? spec.substring(start, end).indexOf(':') : -1;
    if (volume >= 0 && (spec.substring(start, start + volume).indexOf('/') >= 0
                        || spec.substring(start, start + volume).indexOf('?') >= 0))
      volume = -1;
    if (file == null || file.length() == 0 || volume > 0
        || (start < end && spec.charAt(start) == '/'))
"""),
    ("""	if (lastSlash < 0)
	  file = spec.substring(start, end);
""", """	if (lastSlash < 0)
	  file = (amiga ? file.substring(0, file.indexOf(':') + 1) : "")
		 + spec.substring(start, end);
"""),
])

# "page?a=b:c" has no protocol: that begins with a letter and has only a few
# other characters
patch("java/net/URL.java", [
    ("""        && (colon < (slash = spec.indexOf('/')) || slash < 0))
""", """        && (colon < (slash = spec.indexOf('/')) || slash < 0)
        && isProtocol(spec, colon))
"""),
    ("""  public URL(URL context, String spec, URLStreamHandler ph)
    throws MalformedURLException
  {
""", """  public URL(URL context, String spec, URLStreamHandler ph)
    throws MalformedURLException
  {
    if (spec == null)
      throw new MalformedURLException("no address");
"""),
])
path = os.path.join(CP, "java/net/URL.java")
with open(path, encoding="latin-1") as f:
    s = f.read()
with open(path, "w", encoding="latin-1") as f:
    f.write(s[:s.rindex("}")] + """
  private static boolean isProtocol(String spec, int end)
  {
    for (int i = 0; i < end; i++)
      {
        char c = spec.charAt(i);
        if (! Character.isLetter(c)
            && (i == 0 || ! Character.isDigit(c) && "+-. ".indexOf(c) < 0))
          return false;
      }
    return true;
  }
}
""")

# --- https ---
# Certificates with keys for elliptic curves could not be read at all, and
# the usual algorithms of today had no names.
X = "gnu/java/security/x509/X509Certificate.java"
patch(X, [
    ("    subjectKey = spkFac.generatePublic(new X509EncodedKeySpec(spki.getEncoded()));\n", """    try
      {
        subjectKey = spkFac.generatePublic(new X509EncodedKeySpec(spki.getEncoded()));
      }
    catch (java.security.spec.InvalidKeySpecException e)
      {
        DERReader key = new DERReader(spki.getEncoded());
        key.read();
        key.read();
        String id = key.read().getValue().toString();
        subjectKey = new OtherPublicKey(id.equals("1.2.840.10045.2.1") ? "EC" : id, spki.getEncoded());
      }
"""),
    ("""    return "unknown";
  }
""", """    String id = sigAlgId.toString();
    if (id.equals("1.2.840.113549.1.1.11"))
      return "SHA256withRSA";
    if (id.equals("1.2.840.113549.1.1.12"))
      return "SHA384withRSA";
    if (id.equals("1.2.840.113549.1.1.13"))
      return "SHA512withRSA";
    if (id.equals("1.2.840.10045.4.3.2"))
      return "SHA256withECDSA";
    if (id.equals("1.2.840.10045.4.3.3"))
      return "SHA384withECDSA";
    return id;
  }
"""),
])
patch("gnu/java/security/x509/ext/GeneralNames.java", [
    ("name.getTagClass() != DER.APPLICATION", "name.getTagClass() != DER.CONTEXT"),
])

# Class-Path in the manifest of a JAR: these JARs and directories are searched
# right behind it. The manifest is read when the JAR is first searched
patch('java/net/URLClassLoader.java', [
    ("""    int max = urls.size();
    for (int i = 0; i < max; i++)
      {
        URLLoader loader = (URLLoader) urlinfos.elementAt(i);
        if (loader == null)
          continue;
""", """    for (int i = 0; ; i++)
      {
        URLLoader loader;
        synchronized (urlinfos)
          {
            if (i >= urlinfos.size())
              break;
            loader = (URLLoader) urlinfos.elementAt(i);
            if (i >= searched)
              {
                searched = i + 1;
                if (loader instanceof JarURLLoader)
                  addClassPath((JarURLLoader) loader, i + 1);
              }
          }
"""),
    ("  private Resource findURLResource(String resourceName)\n", """  /** How many of urlinfos had a look at their Class-Path */
  private int searched;

  private void addClassPath(JarURLLoader loader, int position)
  {
    String path = loader.classPath();
    if (path == null)
      return;
    java.util.StringTokenizer t = new java.util.StringTokenizer(path, " ");
    while (t.hasMoreTokens())
      try
        {
          URL url = new URL(loader.baseURL, t.nextToken());
          URLLoader next = getLoader(url);
          if (! urlinfos.contains(next))
            urlinfos.add(position++, next);
        }
      catch (MalformedURLException e)
        {
          // (as the JDK)
        }
  }

  private Resource findURLResource(String resourceName)
"""),
    # The loader of an URL
    ("""  private void addURLImpl(URL newUrl)
  {
    synchronized (urlloaders)
      {
        if (newUrl == null)
          return; // Silently ignore...
""", """  private void addURLImpl(URL newUrl)
  {
    if (newUrl == null)
      return; // Silently ignore...
    urls.add(newUrl);
    urlinfos.add(getLoader(newUrl));
  }

  private URLLoader getLoader(URL newUrl)
  {
    synchronized (urlloaders)
      {
"""),
    ("""            urlloaders.put(newUrl, loader);
          }

        urls.add(newUrl);
        urlinfos.add(loader);
""", """            urlloaders.put(newUrl, loader);
          }
        return loader;
"""),
    ("""    Manifest getManifest()
    {
      try
""", """    /** Class-Path of the manifest, read without the rest of it */
    String classPath()
    {
      if (jarfile == null)
        return null;
      try
        {
          JarEntry entry = jarfile.getJarEntry(JarFile.MANIFEST_NAME);
          if (entry == null)
            return null;
          java.io.BufferedReader in = new java.io.BufferedReader(
            new java.io.InputStreamReader(jarfile.getInputStream(entry), "UTF-8"), 512);
          try
            {
              String line = in.readLine();
              while (line != null && line.length() > 0)
                {
                  String next = in.readLine();
                  while (next != null && next.startsWith(" "))
                    {
                      line += next.substring(1);
                      next = in.readLine();
                    }
                  if (line.regionMatches(true, 0, "Class-Path:", 0, 11))
                    return line.substring(11).trim();
                  line = next;
                }
            }
          finally
            {
              in.close();
            }
        }
      catch (IOException e)
        {
        }
      return null;
    }

    Manifest getManifest()
    {
      try
"""),
])
