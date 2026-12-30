#!/usr/bin/env python3
"""Collects the sources for extra.zip: packages of Java 1.4 that only few
programs need (XML, java.util.prefs, java.beans, java.sql, javax.sound, javax.imageio, printing, https, javax.crypto, javax.naming with LDAP, ...).

They come from GNU Classpath 0.92, corrected here where they need something
that JAmiga does not have or where they were wrong; JAmiga's own parts are in
classpath/de/jamiga/xml, xpath, xslt, prefs, sound, imageio, ssl, crypto and ldap. The core stays as it is: a class that
is in classes.zip or swing.zip already is not taken.

- The SAX parser is AElfred 2 (gnu.xml.aelfred2). The other one of 0.92,
  gnu.xml.stream, needs several times as much work for each character, and
  javax.xml.stream is not part of Java 1.4.
- DOM trees are those of gnu.xml.dom, made by de.jamiga.xml.DocBuilderFactory;
  "load and save" and XPath of DOM Level 3 are left out.
- XPath and XSLT are JAmiga's own (de.jamiga.xpath, de.jamiga.xslt): those of
  0.92 give wrong results for many stylesheets.

Usage: ci/extra.py <classpath-0.12 dir> <classpath-0.92 dir> <built classes> <dir for the sources>
Called by ci/classpath.sh. Prints the files to compile; javac finds the rest.
"""
import os
import re
import shutil
import sys

OLD, NEW, HAVE, SRC = sys.argv[1:5]
HERE = os.path.dirname(os.path.abspath(__file__))
AWT = os.path.exists(os.path.join(HAVE, 'java/awt/Component.class'))
roots = []


def take(name, base='', src=NEW, root=False):
    """Copies a file or a directory (without those below it)"""
    a = os.path.join(src, base, name)
    if os.path.isdir(a):
        for f in sorted(os.listdir(a)):
            if f.endswith('.java'):
                take(name + '/' + f, base, src, root)
        return
    if os.path.exists(os.path.join(HAVE, name[:-5] + '.class')):
        return
    b = os.path.join(SRC, name)
    os.makedirs(os.path.dirname(b), exist_ok=True)
    s = open(a, encoding='utf-8', errors='replace').read()
    s = s.replace('StringBuilder', 'StringBuffer')
    s = s.replace('import gnu.classpath.SystemProperties;\n', '')
    s = s.replace('SystemProperties.getProperty', 'System.getProperty')
    # No Turkish i in keywords, see ci/i18n.py
    s = re.sub(r'\.to(Lower|Upper)Case ?\(\)', r'.to\1Case(java.util.Locale.ENGLISH)', s)
    open(b, 'w', encoding='latin-1', errors='replace', newline='').write(s)
    if root:
        roots.append(b)


def drop(*names):
    for n in names:
        n = os.path.join(SRC, n)
        os.remove(n)
        if n in roots:
            roots.remove(n)


def read(name):
    return open(os.path.join(SRC, name), encoding='latin-1', newline='').read()


def write(name, s):
    open(os.path.join(SRC, name), 'w', encoding='latin-1', newline='').write(s)


def patch(name, reps):
    """Replaces texts that must occur exactly once (or n times: third item)"""
    s = read(name)
    for r in reps:
        n = r[2] if len(r) > 2 else 1
        assert s.count(r[0]) == n, (name, s.count(r[0]), r[0])
        s = s.replace(r[0], r[1])
    write(name, s)


def cut(name, start, end, new=''):
    """Replaces everything from start up to (not including) end, None: the last brace"""
    s = read(name)
    assert s.count(start) == 1, (name, start)
    a = s.index(start)
    b = s.rindex('}') if end is None else s.index(end, a)
    write(name, s[:a] + new + s[b:])


# ----- XML -----

for d in ('org/xml/sax', 'org/xml/sax/ext', 'org/xml/sax/helpers'):
    take(d, 'external/sax', root=True)
for d in ('org/w3c/dom', 'org/w3c/dom/events', 'org/w3c/dom/traversal', 'org/w3c/dom/ranges'):
    take(d, 'external/w3c_dom', root=True)
for d in ('views', 'stylesheets'):
    take('org/w3c/dom/' + d, 'external/w3c_dom')
for d in ('parsers', 'transform', 'transform/dom', 'transform/sax', 'transform/stream', 'xpath', 'namespace'):
    take('javax/xml/' + d, root=True)
take('javax/xml/XMLConstants.java', root=True)
for d in ('dom', 'aelfred2'):
    take('gnu/xml/' + d)
for f in ('EventFilter', 'EventConsumer', 'NSFilter', 'ValidationConsumer', 'WellFormednessFilter'):
    take('gnu/xml/pipeline/%s.java' % f)
take('gnu/xml/util/Resolver.java')
# "Load and save"; what de.jamiga.xml and classpath/gnu/xml do instead
drop('gnu/xml/dom/DomDocumentBuilder.java', 'gnu/xml/dom/DomDocumentBuilderFactory.java',
     'gnu/xml/dom/Consumer.java', 'gnu/xml/dom/JAXPFactory.java',
     'gnu/xml/dom/DomXPathExpression.java', 'gnu/xml/dom/DomXPathNSResolver.java',
     'gnu/xml/dom/DomXPathResult.java', 'gnu/xml/dom/DomNSResolverContext.java')

# Loaded by name
for f in ('gnu/xml/aelfred2/JAXPFactory.java', 'gnu/xml/dom/ImplementationList.java'):
    roots.append(os.path.join(SRC, f))
OWN = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'classpath')
for f in ('de/jamiga/xpath/XPathFactoryImpl.java', 'de/jamiga/xslt/TransformerFactoryImpl.java'):
    roots.append(os.path.join(OWN, f))

# No javax.xml.validation (JAXP 1.3)
for f in ('DocumentBuilderFactory', 'SAXParserFactory', 'DocumentBuilder', 'SAXParser'):
    name = 'javax/xml/parsers/%s.java' % f
    s = read(name)
    s = s.replace('import javax.xml.validation.Schema;\n', '').replace('  private Schema schema;\n', '')
    s = re.sub(r'  /\*\*(?:(?!\*/).)*?\*/\n  public (?:Schema getSchema\(\)|void setSchema\(Schema schema\))\n  \{.*?\n  \}\n', '', s, flags=re.S)
    assert 'Schema' not in s, name
    write(name, s)
patch('javax/xml/parsers/SAXParserFactory.java', [('gnu.xml.stream.SAXParserFactory()', 'gnu.xml.aelfred2.JAXPFactory()')])
patch('javax/xml/parsers/DocumentBuilderFactory.java', [('gnu.xml.dom.DomDocumentBuilderFactory()', 'de.jamiga.xml.DocBuilderFactory()')])

patch('javax/xml/xpath/XPathFactory.java', [('"gnu.xml.xpath.XPathFactoryImpl"', '"de.jamiga.xpath.XPathFactoryImpl"')])

patch('javax/xml/transform/TransformerFactory.java', [('"gnu.xml.transform.TransformerFactoryImpl"', '"de.jamiga.xslt.TransformerFactoryImpl"')])

# The driver without a property
patch('org/xml/sax/helpers/XMLReaderFactory.java', [
    ('	    // EXAMPLE:\n', '	    className = "gnu.xml.aelfred2.XmlReader";\n\n	    // EXAMPLE:\n'),
])
# (by reflection, for Java 1.1)
cut('org/xml/sax/helpers/NewInstance.java', '        Method m = null;\n', '    }\n}\n',
    '        return Thread.currentThread().getContextClassLoader();\n')

s = read('gnu/xml/dom/DomImpl.java')
s = re.sub(r'import (org\.w3c\.dom\.ls|gnu\.xml\.dom\.(ls|html2))\.\w+;\n', '', s)
s = s.replace('DOMImplementation, DOMImplementationLS', 'DOMImplementation')
write('gnu/xml/dom/DomImpl.java', s)
cut('gnu/xml/dom/DomImpl.java', '  // -- DOMImplementationLS --', None)
cut('gnu/xml/dom/DomImpl.java', '    else if ("xpath".equals(name))', '    // views')
cut('gnu/xml/dom/DomImpl.java', '    else if ("ls".equals(name)', '    else if ("events".equals(name)')
cut('gnu/xml/dom/DomImpl.java', '        if ("html".equalsIgnoreCase(feature) ||', '        return this;')

# Programs use protocols of their own (log4j: "dummy:") with an EntityResolver
patch('gnu/xml/aelfred2/SAXDriver.java', [('''        // Let unknown URI schemes pass through unless we need
        // the JVM to map them to i/o streams for us...
''', '''        // Let unknown URI schemes pass through
        try
          {
            java.net.URI uri = new java.net.URI(systemId);
            if (!uri.isAbsolute() && baseURI != null)
              uri = new java.net.URI(baseURI).resolve(uri);
            if (uri.isAbsolute())
              return uri.toString();
          }
        catch (java.net.URISyntaxException x)
          {
          }
''')])
patch('gnu/xml/aelfred2/XmlParser.java', [
    # URLConnection prepares dates for the header first: 6 s on an A1200
    ('''        externalEntity = url.openConnection();
        externalEntity.connect();
        is = externalEntity.getInputStream();
''', '''        if (url.getProtocol().equals("file") && url.getHost().length() == 0)
          is = new java.io.FileInputStream(gnu.java.net.protocol.file.Connection.file(url));
        else
          {
            externalEntity = url.openConnection();
            externalEntity.connect();
            is = externalEntity.getInputStream();
          }
'''),
    ('import gnu.java.security.action.GetPropertyAction;\n', ''),
    ('    GetPropertyAction a = new GetPropertyAction(key);\n', ''),
    ('AccessController.doPrivileged(a)', 'System.getProperty(key)'),
    # "#FIXED %value;"
    ('            requireWhitespace();\n            value = readLiteral(flags);\n          }\n        else if (tryRead("REQUIRED"))',
     '            expandPE = saved;\n            requireWhitespace();\n            expandPE = false;\n            value = readLiteral(flags);\n          }\n        else if (tryRead("REQUIRED"))'),
    # UTF-16BE and UTF-16LE have no byte order mark (as Xerces)
    ('        encoding = ENCODING_UCS_2_12;\n        error("no byte-order mark for UCS-2 entity");\n', '        encoding = ENCODING_UCS_2_12;\n'),
    ('        encoding = ENCODING_UCS_2_21;\n        error("no byte-order mark for UCS-2 entity");\n', '        encoding = ENCODING_UCS_2_21;\n'),
    # Unknown entities are no error if there is an external DTD, even an empty
    # one that an EntityResolver gave
    ('  private boolean skippedPE;\n', '  private boolean skippedPE;\n  private boolean externalDTD;\n'),
    ('    skippedPE = false;\n', '    skippedPE = false;\n    externalDTD = false;\n'),
    ('    if (ids.systemId != null || subset != null)\n      {\n', '    if (ids.systemId != null || subset != null)\n      {\n        externalDTD = true;\n'),
    ('        if (skippedPE && !docIsStandalone)\n', '        if ((skippedPE || externalDTD) && !docIsStandalone)\n'),
])

# Attributes have a local name also without namespaces, as with Xerces
patch('gnu/xml/aelfred2/SAXDriver.java', [
    ('      this.nameSpace = "";\n', '      this.nameSpace = "";\n      this.localName = name;\n'),
])

# Events for each change of a tree cost more than the change: they are made
# once a program has asked for them. And no NullPointerException for the
# changes of an element that is not in a tree.
D = 'gnu/xml/dom/DomNode.java'
patch(D, [
    ('  static final boolean reportMutations = true;', '  static boolean reportMutations;'),
    # For the order of nodes in de.jamiga.xpath
    ('  int index; //', '  public int index; //'),
    ('  int depth; //', '  public int depth; //'),
    ('        if (current.depth >= ANCESTORS_INIT)', '        if (current != null && current.depth >= ANCESTORS_INIT)'),
    ('        if (current.depth > 0)\n', '        if (current != null && current.depth > 0)\n'),
    # A HashSet for each node only if it is needed
    ('    this.listeners = new HashSet();\n', ''),
    ('        node.listeners = new HashSet();\n', '        node.listeners = null;\n'),
    ('    listeners.add(record);\n', '''    reportMutations = true;
    if (listeners == null)
      listeners = new HashSet();
    listeners.add(record);
'''),
    ('    listeners.remove(new ', '    if (listeners == null)\n      return;\n    listeners.remove(new '),
    # getElementsByTagName(): see classpath/gnu/xml/dom/TagList.java
    ('    return new ShadowList(null, tag);\n', '    return new TagList(this, null, tag);\n'),
    ('    return new ShadowList(namespace, local);\n', '    return new TagList(this, namespace == null ? "" : namespace, local);\n'),
    ('            child.index = length++;\n', '            child.index = length++;\n            changed(child);\n'),
    # (the length was not counted)
    ('            int i = ref.index;\n            child.setDepth', '            length++;\n            changed(child);\n            int i = ref.index;\n            child.setDepth'),
])
cut(D, '  //\n  // This shadow class is GC-able', '  //\n  // EventTarget support', '''  /** Tells the lists of elements (TagList) that they have to search again */
  private void changed(DomNode child)
  {
    if (child.nodeType != ELEMENT_NODE && child.nodeType != ENTITY_REFERENCE_NODE)
      return;
    DomDocument document = nodeType == DOCUMENT_NODE ? (DomDocument) this : owner;
    if (document != null)
      document.changes++;
  }

''')
# With a fragment, the links between the nodes were wrong
cut(D, '        DomEvent.DomMutationEvent event = getMutationEvent();\n        boolean doFree = (event != null);\n            \n        if (child', '        return ref;\n      }\n    catch (ClassCastException e)\n      {\n        throw new DomDOMException(DOMException.WRONG_DOCUMENT_ERR,\n                                  null, newChild, 0);', '''        if (child == ref)
          return ref;
        if (child.nodeType == DOCUMENT_FRAGMENT_NODE)
          for (DomNode ctx = child.first; ctx != null; ctx = ctx.next)
            checkMisc(ctx);
        else
          checkMisc(child);
        if (ref == null || ref.parent != this)
          throw new DomDOMException(DOMException.NOT_FOUND_ERR, null, ref, 0);
        DomNode behind = ref.next == child ? child.next : ref.next;
        removeChild(ref);
        insertBefore(child, behind);
''')
# The search for the child is not needed: it is known to be one
cut(D, '        for (DomNode child = first; child != null; child = child.next)\n          {\n            if (child == ref)', "    catch (ClassCastException e)\n      {\n        throw new DomDOMException(DOMException.WRONG_DOCUMENT_ERR,\n                                  null, refChild, 0);", '''        if (reportMutations)
          removalEvent(null, ref);
        length--;
        changed(ref);
        if (ref.previous != null)
          ref.previous.next = ref.next;
        if (ref.next != null)
          ref.next.previous = ref.previous;
        if (first == ref)
          first = ref.next;
        if (last == ref)
          last = ref.previous;
        for (DomNode ctx = ref.next; ctx != null; ctx = ctx.next)
          ctx.index--;
        ref.parent = null;
        ref.setDepth(0);
        ref.index = 0;
        ref.previous = null;
        ref.next = null;
        return ref;
      }
''')
# Loops over getChildNodes() counted from the first child each time
cut(D, '    DomNode child = first;\n    int count = 0;\n    while (child != null && count < index)', '  }\n\n  /**\n   * <b>DOM L1 (NodeList)</b>\n   * Returns the number', '''    if (index < 0 || index >= length)
      return null;
    DomDocument document = nodeType == DOCUMENT_NODE ? (DomDocument) this : owner;
    DomNode child = document == null ? null : document.lastItem;
    if (child == null || child.parent != this || child.index > 2 * index)
      child = first;
    while (child != null && child.index < index)
      child = child.next;
    while (child != null && child.index > index)
      child = child.previous;
    if (document != null)
      document.lastItem = child;
    return child;
''')
patch('gnu/xml/dom/DomDocument.java', [
    ('  boolean building; //', '''  /** Counts the elements that came and went, for TagList */
  int changes;
  /** The child found by item() last */
  DomNode lastItem;
  boolean building; //'''),
])
patch('gnu/xml/dom/DomNsNode.java', [
    ('  private String prefix;', '  String prefix;'),
    ('    this.prefix = prefix.intern();\n', '    this.prefix = prefix.intern();\n    name = (prefix + ":" + localName).intern();\n'),
])
patch('gnu/xml/dom/DomImpl.java', [('DomNode.reportMutations\n             && ', '')])
# Names made without namespaces have no prefix, local name and URI. The
# parser gives default values itself, and #IMPLIED ones have none.
D = 'gnu/xml/dom/DomDocument.java'
cut(D, '    if (name.startsWith("xml:"))\n      {\n        element = createElementNS(null, name);', '    defaultAttributes(element, name);\n    return element;\n  }\n\n  /**\n   * <b>DOM L2</b>', '''    DomElement domElement = new DomElement(this, null, name);
    domElement.localName = null;
    domElement.prefix = null;
    element = domElement;
''')
cut(D, '    if (name.startsWith("xml:"))\n      {\n        return createAttributeNS(XMLConstants.XML_NS_URI, name);', '  }\n\n  /**\n   * <b>DOM L2</b>\n   * Returns a newly created attribute', '''    DomAttr ret = new DomAttr(this, null, name);
    ret.localName = null;
    ret.prefix = null;
    return ret;
''')
patch('gnu/xml/dom/DomExtern.java', [('  public final String getLocalName()\n  {\n    return name;', '  public final String getLocalName()\n  {\n    return null;')])
patch(D, [
    # Halves of characters beyond 0xffff
    ('            (c >= 0xe000 && c <= 0xfffd) ||\n', '            (c >= 0xd800 && c <= 0xfffd) ||\n'),
    ('            String value = attr.value;\n', '            String value = attr.value;\n            if (value == null || building)\n              continue;\n'),
])

s = read(D)
s = re.sub(r'import org\.w3c\.dom\.xpath\.\w+;\n', '', s).replace('DocumentTraversal, XPathEvaluator', 'DocumentTraversal')
write(D, s)
cut(D, '  // -- XPathEvaluator --', None)
# importNode(): nodes with a local name keep it, and default attributes stay
patch(D, [
    ('        if (attr_nsuri != null)\n', '        if (src.getLocalName() != null)\n'),
    ('        if (elem_nsuri != null)\n', '        if (src.getLocalName() != null)\n'),
    ('            Attr a = (Attr) srcAttrs.item(i);\n            Attr dflt;\n',
     '            Attr a = (Attr) srcAttrs.item(i);\n            Attr dflt;\n            if (!a.getSpecified())\n              continue;\n'),
])
# (all attributes had the index 0)
patch('gnu/xml/dom/DomNamedNodeMap.java', [('reparent(node, nodeName, 0);', 'reparent(node, nodeName, length - 1);')])

# EventFilter knew the filters by reflection; XInclude is left out
patch('gnu/xml/pipeline/EventFilter.java', [
    ('	    ((XIncludeFilter)consumer).setSavingPrefixes (prefixes);\n', '	    ;\n'),
    ('	xincClass = loadClass (loader, "gnu.xml.pipeline.XIncludeFilter");\n', ''),
])

# ----- java.util.prefs -----

take('java/util/prefs', root=True)
take('gnu/java/util/prefs/EventDispatcher.java')
# childRemoved() is for the listeners of the parent, not of the removed node
patch('java/util/prefs/AbstractPreferences.java', [('''        if (nodeListeners != null)
          fire(new NodeChangeEvent(parent, this), false);
''', '''        if (parent.nodeListeners != null)
          parent.fire(new NodeChangeEvent(parent, this), false);
''')])
cut('java/util/prefs/Preferences.java', '            // Still no factory? Try to see if we have one defined', '        }\n	\n        return factory;',
    '''            // The own one keeps each tree in a file
            if (factory == null)
              factory = new de.jamiga.prefs.FileFactory();
''')
patch('java/util/prefs/Preferences.java', [
    ('''        PreferencesFactory factory = getFactory();
        NodeReader reader = new NodeReader(is, factory);
        reader.importPreferences();
''', '''        getFactory();
        de.jamiga.prefs.PreferencesXML.read(is);
'''),
    ('import gnu.java.util.prefs.NodeReader;\n', ''),
    ('import gnu.classpath.ServiceFactory;\n', ''),
])
patch('java/util/prefs/AbstractPreferences.java', [
    ('import gnu.java.util.prefs.NodeWriter;\n', ''),
    ('''        NodeWriter nodeWriter = new NodeWriter(this, os);
        nodeWriter.writePrefs();
''', '        de.jamiga.prefs.PreferencesXML.write(this, os, false);\n'),
    ('''        NodeWriter nodeWriter = new NodeWriter(this, os);
        nodeWriter.writePrefsTree();
''', '        de.jamiga.prefs.PreferencesXML.write(this, os, true);\n'),
    ('(AbstractPreferences[]) childCache.values().toArray()',
     '(AbstractPreferences[]) childCache.values().toArray(new AbstractPreferences[childCache.size()])'),
])

# ----- javax.sound -----

# AudioSystem, AudioInputStream and Track are JAmiga's own (classpath/javax/sound)
for d in ('javax/sound/sampled', 'javax/sound/sampled/spi', 'javax/sound/midi', 'javax/sound/midi/spi', 'gnu/javax/sound/midi/file'):
    take(d, root=True)
drop('javax/sound/sampled/AudioSystem.java', 'javax/sound/sampled/AudioInputStream.java', 'javax/sound/midi/Track.java')
for f in ('javax/sound/sampled/AudioSystem.java', 'javax/sound/sampled/AudioInputStream.java', 'javax/sound/midi/Track.java'):
    roots.append(os.path.join(OWN, f))
# The simple sounds of java.applet
if AWT:
    roots.append(os.path.join(OWN, 'de/jamiga/sound/AppletClip.java'))
S = 'javax/sound/sampled/'
# Names and texts as in the JDK: programs compare and show them
patch(S + 'AudioFormat.java', [('"alaw"', '"ALAW"'), ('"ulaw"', '"ULAW"'), ('"pcm_signed"', '"PCM_SIGNED"'), ('"pcm_unsigned"', '"PCM_UNSIGNED"'),
    ('      return super.equals(o);\n', '      return o instanceof Encoding && toString().equals(o.toString());\n'),
    ('      return super.hashCode();\n', '      return toString().hashCode();\n')])
cut(S + 'AudioFormat.java', '    if (! encoding.equals(fmt.encoding)\n', '  }\n', '''    return encoding.equals(fmt.encoding)
      && (fmt.channels == AudioSystem.NOT_SPECIFIED || channels == fmt.channels)
      && (fmt.sampleRate == AudioSystem.NOT_SPECIFIED || sampleRate == fmt.sampleRate)
      && (fmt.sampleSizeInBits == AudioSystem.NOT_SPECIFIED || sampleSizeInBits == fmt.sampleSizeInBits)
      && (fmt.frameRate == AudioSystem.NOT_SPECIFIED || frameRate == fmt.frameRate)
      && (fmt.frameSize == AudioSystem.NOT_SPECIFIED || frameSize == fmt.frameSize)
      && (sampleSizeInBits <= 8 || bigEndian == fmt.bigEndian);
''')
cut(S + 'AudioFormat.java', '    StringBuffer result = new StringBuffer();\n', '  }\n', '''    int any = AudioSystem.NOT_SPECIFIED;
    boolean pcm = encoding.equals(Encoding.PCM_SIGNED) || encoding.equals(Encoding.PCM_UNSIGNED);
    StringBuffer result = new StringBuffer();
    if (encoding != null)
      result.append(encoding).append(' ');
    result.append(sampleRate == any ? "unknown sample rate, " : sampleRate + " Hz, ");
    result.append(sampleSizeInBits == any ? "unknown bits per sample, " : sampleSizeInBits + " bit, ");
    result.append(channels == 1 ? "mono, " : channels == 2 ? "stereo, "
                  : channels == any ? " unknown number of channels, " : channels + " channels, ");
    result.append(frameSize == any ? "unknown frame size, " : frameSize + " bytes/frame, ");
    if (Math.abs(sampleRate - frameRate) > 0.00001)
      result.append(frameRate == any ? "unknown frame rate, " : frameRate + " frames/second, ");
    if (sampleSizeInBits > 8 || sampleSizeInBits == any || ! pcm && sampleSizeInBits != 8)
      result.append(bigEndian ? "big-endian" : "little-endian");
    return result.toString();
''')
patch(S + 'AudioFileFormat.java', [('"AIFC", "aifc"', '"AIFF-C", "aifc"'), ('"AIFF", "aiff"', '"AIFF", "aif"')])
cut(S + 'AudioFileFormat.java', '    return ("byteLength=" + byteLength', '  }\n', '''    int any = AudioSystem.NOT_SPECIFIED;
    return (type != null ? type + " (." + type.getExtension() + ") file" : "unknown file format")
      + (byteLength != any ? ", byte length: " + byteLength : "") + ", data format: " + format
      + (frameLength != any ? ", frame length: " + frameLength : "");
''')
patch(S + 'LineEvent.java', [('"close"', '"Close"'), ('"open"', '"Open"'), ('"start"', '"Start"'), ('"stop"', '"Stop"')])
cut(S + 'LineEvent.java', '    return ("type=" + type', '  }\n', '    return type + " event from line " + line;\n')
patch(S + 'FloatControl.java', [('"AUX return"', '"AUX Return"'), ('"AUX send"', '"AUX Send"'), ('"Master gain"', '"Master Gain"'),
    ('"Reverb return"', '"Reverb Return"'), ('"Reverb send"', '"Reverb Send"'), ('"Sample rate"', '"Sample Rate"'),
    ('    if (value < minimum || value > maximum)\n      throw new IllegalArgumentException("value out of range");\n',
     '    if (value > maximum || value < minimum)\n      throw new IllegalArgumentException("Requested value " + value + (value > maximum ? " exceeds allowable maximum value "'
     ' + maximum : " smaller than allowable minimum value " + minimum) + ".");\n'),
    ('    return super.toString() + ": " + value;\n',
     '    return getType() + " with current value: " + value + " " + units + " (range: " + minimum + " - " + maximum + ")";\n')])
patch(S + 'BooleanControl.java', [('"Apply reverb"', '"Apply Reverb"'),
    ('super.toString() + ": " + getStateLabel(value)', 'super.toString() + " with current value: " + getStateLabel(getValue())')])
patch(S + 'Control.java', [('    return type.toString();\n', '    return type + " Control";\n')])
# (only one with a single value could be set)
cut(S + 'EnumControl.java', '    for (int i = 0; i < values.length; ++i)\n', '  }\n\n', '''    for (int i = 0; i < values.length; ++i)
      if (values[i].equals(value))
        {
          this.value = value;
          return;
        }
    throw new IllegalArgumentException("Requested value " + value + " is not supported.");
''')
patch(S + 'EnumControl.java', [('super.toString() + ": " + value', 'getType() + " with current value: " + getValue()')])
patch(S + 'Line.java', [('      return klass.equals(other.klass);\n', '      return getClass().isInstance(other) && klass.isAssignableFrom(other.klass);\n')])
cut(S + 'Line.java', '      return klass.toString();\n', '    }\n', '''      String name = klass.toString();
      return name.startsWith("interface javax.sound.sampled.") ? "interface " + name.substring(30) : name;
''')
cut(S + 'DataLine.java', '      StringBuffer result = new StringBuffer();\n', '    }\n  }\n', '''      StringBuffer result = new StringBuffer(super.toString());
      int any = AudioSystem.NOT_SPECIFIED;
      if (formats.length == 1 && formats[0] != null)
        result.append(" supporting format ").append(formats[0]);
      else if (formats.length > 1)
        result.append(" supporting ").append(formats.length).append(" audio formats");
      if (minBufferSize != any && maxBufferSize != any)
        result.append(", and buffers of ").append(minBufferSize).append(" to ").append(maxBufferSize).append(" bytes");
      else if (minBufferSize != any && minBufferSize > 0)
        result.append(", and buffers of at least ").append(minBufferSize).append(" bytes");
      else if (maxBufferSize != any)
        result.append(", and buffers of up to ").append(minBufferSize).append(" bytes");
      return result.toString();
''')
patch(S + 'DataLine.java', [
    ('      if (minBufferSize < other.minBufferSize\n	  || maxBufferSize > other.maxBufferSize)\n',
     '      if (minBufferSize >= 0 && other.minBufferSize >= 0 && minBufferSize < other.minBufferSize\n'
     '          || maxBufferSize >= 0 && other.maxBufferSize >= 0 && maxBufferSize > other.maxBufferSize)\n')])
# JAmiga's providers come first, without a search of the class path
s = read('javax/sound/midi/MidiSystem.java')
s = s.replace('import gnu.classpath.ServiceFactory;\n', 'import de.jamiga.sound.MidiProvider;\nimport de.jamiga.sound.Providers;\n').replace('ServiceFactory.lookupProviders(', 'Providers.of(')
write('javax/sound/midi/MidiSystem.java', s)
# The default sequencer has a synthesizer already (Java 5: or not, if asked so)
s = read('javax/sound/midi/MidiSystem.java')
for kind, new in (('Receiver getReceiver', '    return MidiProvider.getReceiver();\n'),
                  ('Transmitter getTransmitter', '    return MidiProvider.getTransmitter();\n'),
                  ('Sequencer getSequencer', '''    return getSequencer(true);
  }

  public static Sequencer getSequencer(boolean connected) throws MidiUnavailableException
  {
    return MidiProvider.getSequencer(connected);
''')):
    s, n = re.subn(r'(  public static %s\(\) throws MidiUnavailableException\n  \{\n).*?(\n  \})' % kind, lambda m: m.group(1) + new.rstrip('\n') + m.group(2), s, flags=re.S)
    assert n == 1, kind
write('javax/sound/midi/MidiSystem.java', s)
# Loops came with Java 5, but many programs use them
patch('javax/sound/midi/Sequencer.java', [('public interface Sequencer extends MidiDevice\n{\n', '''public interface Sequencer extends MidiDevice
{
  int LOOP_CONTINUOUSLY = -1;

  void setLoopStartPoint(long tick);

  long getLoopStartPoint();

  void setLoopEndPoint(long tick);

  long getLoopEndPoint();

  void setLoopCount(int count);

  int getLoopCount();

''')])
M = 'javax/sound/midi/Sequence.java'
cut(M, '      // FIXME\n      // How can this', '    }\n    else\n', '''      // Quarter notes: the tempo events of all tracks tell their length
      java.util.TreeMap tempos = new java.util.TreeMap();
      for (Iterator i = tracks.iterator(); i.hasNext();)
        {
          Track track = (Track) i.next();
          for (int j = 0; j < track.size(); j++)
            {
              byte[] m = track.get(j).getMessage().getMessage();
              if (m.length >= 6 && m[0] == -1 && m[1] == 0x51)
                tempos.put(new Long(track.get(j).getTick()),
                           new Integer((m[3] & 255) << 16 | (m[4] & 255) << 8 | m[5] & 255));
            }
        }
      long micros = 0;
      long tick = 0;
      int tempo = 500000;
      for (Iterator i = tempos.entrySet().iterator(); i.hasNext();)
        {
          java.util.Map.Entry e = (java.util.Map.Entry) i.next();
          long next = ((Long) e.getKey()).longValue();
          micros += (next - tick) * tempo;
          tick = next;
          tempo = ((Integer) e.getValue()).intValue();
        }
      return (micros + (tickLength - tick) * tempo) / resolution;
''')
cut(M, '    // FIXE: not quite', '  }\n', '''    // Only for a synthesizer with instruments to load; the JDK returns none, too
    return new Patch[0];
''')
# (the length was gone when the data were copied)
# (the tracks were missing)
cut('javax/sound/midi/Sequence.java', '  public Sequence(float divisionType, int resolution, int numTracks)\n', '  /**\n   * The division type of this sequence.', '''  public Sequence(float divisionType, int resolution, int numTracks)
    throws InvalidMidiDataException
  {
    init(divisionType, resolution, numTracks);
  }

''')
patch('javax/sound/midi/Sequence.java', [('    while (numTracks > 0)\n      tracks.set(--numTracks, new Track());\n', '    while (numTracks-- > 0)\n      tracks.add(new Track());\n')])
# (a byte is never 0xF0 without the mask: every message was refused)
patch('javax/sound/midi/SysexMessage.java', [('    if (data[0] != SYSTEM_EXCLUSIVE\n        && data[0] != SPECIAL_SYSTEM_EXCLUSIVE)', '    if ((data[0] & 0xff) != SYSTEM_EXCLUSIVE\n        && (data[0] & 0xff) != SPECIAL_SYSTEM_EXCLUSIVE)')])
patch('javax/sound/midi/MetaMessage.java', [('System.arraycopy(data, 0, this.data, index, length);', 'System.arraycopy(data, 0, this.data, index, this.length - index);')])
# de.jamiga.sound.MidiFile reads files several times as fast
drop('gnu/javax/sound/midi/file/MidiFileReader.java', 'gnu/javax/sound/midi/file/MidiDataInputStream.java',
     'gnu/javax/sound/midi/file/ExtendedMidiFileFormat.java')
patch('gnu/javax/sound/midi/file/MidiFileWriter.java', [('      division = resolution & 0x7fff;\n',
    '      division = resolution & 0x7fff;\n    else\n      division = -(int) Math.ceil(divisionType) << 8 | resolution & 0xff;\n')])
# The time before the first event was lost, and the length of the track was
# wrong then. System exclusive messages need their length, and clock signals and
# the like, which a recording may have, cannot be in a file
W = 'gnu/javax/sound/midi/file/MidiFileWriter.java'
cut(W, '    int count = 0, length = 0, i = 0, eventCount = track.size();\n', '  }\n\n', '''    int length = 0;
    long ptick = 0;
    for (int i = 0; i < track.size(); i++)
      {
        MidiEvent me = track.get(i);
        int status = me.getMessage().getStatus();
        if (status > 0xf0 && status < 0xff && status != 0xf7)
          continue;
        int size = me.getMessage().getLength();
        length += dos.variableLengthIntLength((int) (me.getTick() - ptick)) + size;
        if (status == 0xf0 || status == 0xf7)
          length += dos.variableLengthIntLength(size - 1);
        ptick = me.getTick();
      }
    return length;
''')
cut(W, '	int dtime = 0;\n', '      } \n\n    // We', '''        i++;
        byte[] msg = me.getMessage().getMessage();
        int status = me.getMessage().getStatus();
        if (status > 0xf0 && status < 0xff && status != 0xf7)
          continue;
        dos.writeVariableLengthInt((int) (me.getTick() - (pme == null ? 0 : pme.getTick())));
        if (status == 0xf0 || status == 0xf7)
          {
            dos.writeByte(status);
            dos.writeVariableLengthInt(msg.length - 1);
            dos.write(msg, 1, msg.length - 1);
          }
        else
          dos.write(msg);
        pme = me;
''')

# ----- small gaps -----

# Handlers of java.util.logging, for the Logger of 0.12: without them nothing
# was ever printed
take('java/util/logging', src=OLD, root=True)
patch('java/util/logging/SimpleFormatter.java', [
    # The class is not known here, and exceptions were left out
    ("""    buf.append(record.getSourceClassName());
    buf.append(' ');
    buf.append(record.getSourceMethodName());
""", """    if (record.getSourceClassName() == null)
      buf.append(record.getLoggerName());
    else
      {
        buf.append(record.getSourceClassName());
        if (record.getSourceMethodName() != null)
          buf.append(' ').append(record.getSourceMethodName());
      }
"""),
    ("""    return buf.toString();
""", """    if (record.getThrown() != null)
      {
        java.io.StringWriter w = new java.io.StringWriter();
        record.getThrown().printStackTrace(new java.io.PrintWriter(w, true));
        buf.append(w.toString());
      }
    return buf.toString();
"""),
])
take('java/text/Collator.java', root=True)
for f in ('CollationKey', 'RuleBasedCollator', 'CollationElementIterator'):
    take('java/text/%s.java' % f, root=True)
# GNU's rules put all of A-Z before a letter with an accent and say that a and
# \u00e4 are different letters: see classpath/java/text/DictionaryCollator.java
cut('java/text/Collator.java', '    ResourceBundle res;', '  /**\n   * This method returns the current strength', '''    if (loc == null)
      throw new NullPointerException();
    return new DictionaryCollator(loc.getLanguage());
  }

''')
patch('java/text/RuleBasedCollator.java', [
    ('import gnu.classpath.NotImplementedException;\n', ''),
    ('    throws NotImplementedException  // Because', '    // Because')])
patch('java/text/CollationKey.java', [('return key[i] - ck.key[i];', 'return (key[i] & 255) - (ck.key[i] & 255);')])
patch('java/text/Collator.java', [
    ('import gnu.java.locale.LocaleHelper;\n', ''),
    ('LocaleHelper.getCollatorLocales()', 'gnu.java.locale.LocaleData.getAvailableLocales()'),
])
take('java/nio/charset', root=True)
take('java/nio/charset/spi', root=True)
take('gnu/java/nio/charset', root=True)
# Only our own provider: no iconv, no search for others in the class path
patch('java/nio/charset/Charset.java', [
    ('import gnu.classpath.ServiceFactory;\n', ''),
    ('import gnu.java.nio.charset.iconv.IconvProvider;\n', ''),
    ('import java.util.LinkedHashSet;\n', ''),
])
cut('java/nio/charset/Charset.java', '    String useIconv', '    return Provider.provider();')
cut('java/nio/charset/Charset.java', '    if (providers == null)', '    return providers;', '    if (providers == null)\n      providers = new CharsetProvider[0];\n')
# A character set outside Unicode costs one class, not all fifty
P = 'gnu/java/nio/charset/Provider.java'
s = read(P)
a = s.index('    // UTF-16LE (marked)\n')
b = s.index('  }\n', a)
more = s[a:b]
s = s[:a] + s[b:]
write(P, s)
patch(P, [
    ('    if (cs == null)\n     {\n', '''    if (cs == null)
      cs = single(charsetName);
    if (cs == null)
     {
'''),
    ('    addCharset (new ISO_8859_3 ());', more + '    addCharset (new ISO_8859_3 ());'),
])
cut(P, '  public Iterator charsets ()', '  public Iterator charsets ()', '''  /** Loads one of the others by the usual forms of its name */
  private synchronized Charset single (String name)
  {
    StringBuffer b = new StringBuffer();
    String s = name.toLowerCase(java.util.Locale.ENGLISH);
    for (int i = 0; i < s.length(); i++)
      if (s.charAt(i) >= '0' && s.charAt(i) <= '9' || s.charAt(i) >= 'a' && s.charAt(i) <= 'z')
        b.append(s.charAt(i));
    s = b.toString();
    if (s.startsWith("x"))
      s = s.substring(1);
    String[] others = { "latin9", "ISO_8859_15", "l9", "ISO_8859_15", "latin5", "ISO_8859_9", "greek", "ISO_8859_7",
      "arabic", "ISO_8859_6", "hebrew", "ISO_8859_8", "koi8", "KOI_8", "koi8r", "KOI_8", "unicodelittle", "UnicodeLittle",
      "utf16lebom", "UnicodeLittle", "windows874", "MS874", "ms874", "MS874" };
    String[] mac = { "MacCentralEurope", "MacCroatian", "MacCyrillic", "MacDingbat", "MacGreek", "MacIceland", "MacRoman",
      "MacRomania", "MacSymbol", "MacThai", "MacTurkish" };
    String known = null;
    for (int i = 0; i < others.length; i += 2)
      if (s.equals(others[i]))
        known = others[i + 1];
    for (int i = 0; i < mac.length; i++)
      if (s.equalsIgnoreCase(mac[i]))
        known = mac[i];
    if (known != null)
      s = known;
    else if (s.length() == 3 && s.charAt(0) >= '4' && s.charAt(0) <= '8')
      s = "Cp" + s;
    else if (s.startsWith("windows125"))
      s = "Windows" + s.substring(7);
    else if (s.startsWith("cp125"))
      s = "Windows" + s.substring(2);
    else if (s.startsWith("iso8859") && s.length() > 7)
      s = "ISO_8859_" + s.substring(7);
    else if (s.startsWith("ibm"))
      s = "Cp" + s.substring(3);
    else if (s.startsWith("cp"))
      s = "Cp" + s.substring(2);
    else if (! s.startsWith("Cp"))
      return null;
    try
      {
        Charset cs = (Charset) Class.forName("gnu.java.nio.charset." + s).newInstance();
        addCharset (cs);
        return cs;
      }
    catch (Exception e)
      {
        return null;
      }
  }

''')
# What the tables of 0.92 have different from a JDK: byte and character
TABLES = {
    'Cp424': '15:000a b3:2022 bc:203e',
    'Cp874': '85:fffd 91:fffd 92:fffd 93:fffd 94:fffd 95:fffd 96:fffd 97:fffd a0:0e48 db:0e49 dc:0e4a dd:0e4b de:0e4c fc:00a2 fd:00ac fe:00a6 ff:00a0',
    'ISO_8859_7': 'a1:2018 a2:2019 a4:20ac a5:20af aa:037a',
    'ISO_8859_8': 'af:00af fd:200e fe:200f',
    'MacCentralEurope': '7f:007f',
    'MacCroatian': '7f:007f bd:2126 db:00a4',
    'MacCyrillic': '7f:007f a2:00a2 b6:2202 ff:00a4',
    'MacDingbat': '7f:007f 80:fffd 81:fffd 82:fffd 83:fffd 84:fffd 85:fffd 86:fffd 87:fffd 88:fffd 89:fffd 8a:fffd 8b:fffd 8c:fffd 8d:fffd',
    'MacGreek': '7f:007f 9c:00ad af:0387 ff:fffd',
    'MacIceland': '7f:007f bd:2126 db:00a4',
    'MacRoman': '7f:007f',
    'MacRomania': '7f:007f af:015e bd:2126 bf:015f db:00a4 de:0162 df:0163',
    'MacSymbol': '7f:007f be:f8e7 e6:fffd e7:fffd e8:fffd e9:fffd ea:fffd eb:fffd ec:fffd ed:fffd ee:fffd ef:f8f4 f4:fffd f6:fffd f7:fffd f8:fffd f9:fffd fa:fffd fb:fffd fc:fffd fd:fffd fe:fffd',
    'MacThai': '7f:007f 83:f88c 84:f88f 85:f892 86:f895 87:f898 88:f88b 89:f88e 8a:f891 8b:f894 8c:f897 8f:f899 92:f884 93:f889 94:f885 95:f886 96:f887 97:f888 98:f88a 99:f88d 9a:f890 9b:f893 9c:f896 db:feff',
    'MacTurkish': '7f:007f bd:2126 f5:fffd',
}
# The names of a JDK
NAMES = {
    'Cp424': 'IBM424 424 cp424 csIBM424 ebcdic-cp-he ibm-424 ibm424',
    'Cp437': 'IBM437 437 cp437 cspc8codepage437 ibm-437 ibm437 windows-437',
    'Cp737': 'x-IBM737 737 cp737 ibm-737 ibm737',
    'Cp775': 'IBM775 775 cp775 ibm-775 ibm775',
    'Cp850': 'IBM850 850 cp850 cspc850multilingual ibm-850 ibm850',
    'Cp852': 'IBM852 852 cp852 csPCp852 ibm-852 ibm852',
    'Cp855': 'IBM855 855 cp855 cspcp855 ibm-855 ibm855',
    'Cp857': 'IBM857 857 cp857 csIBM857 ibm-857 ibm857',
    'Cp860': 'IBM860 860 cp860 csIBM860 ibm-860 ibm860',
    'Cp861': 'IBM861 861 cp-is cp861 csIBM861 ibm-861 ibm861',
    'Cp862': 'IBM862 862 cp862 csIBM862 cspc862latinhebrew ibm-862 ibm862',
    'Cp863': 'IBM863 863 cp863 csIBM863 ibm-863 ibm863',
    'Cp864': 'IBM864 864 cp864 csIBM864 ibm-864 ibm864',
    'Cp865': 'IBM865 865 cp865 csIBM865 ibm-865 ibm865',
    'Cp866': 'IBM866 866 cp866 csIBM866 ibm-866 ibm866',
    'Cp869': 'IBM869 869 cp-gr cp869 csIBM869 ibm-869 ibm869',
    'Cp874': 'x-IBM874 874 cp874 ibm-874 ibm874',
    'ISO_8859_13': 'ISO-8859-13 8859_13 ISO8859-13 iso8859_13 iso_8859-13',
    'ISO_8859_15': 'ISO-8859-15 8859_15 923 IBM-923 IBM923 ISO-8859-15 ISO8859-15 ISO8859_15 ISO8859_15_FDIS ISO_8859-15 L9 LATIN0 LATIN9 cp923 csISOlatin0 csISOlatin9',
    'ISO_8859_2': 'ISO-8859-2 8859_2 912 ISO8859-2 ISO_8859-2 ISO_8859-2:1987 cp912 csISOLatin2 ibm-912 ibm912 iso-ir-101 iso8859_2 l2 latin2',
    'ISO_8859_3': 'ISO-8859-3 8859_3 913 ISO8859-3 ISO_8859-3 ISO_8859-3:1988 cp913 csISOLatin3 ibm-913 ibm913 iso-ir-109 iso8859_3 l3 latin3',
    'ISO_8859_4': 'ISO-8859-4 8859_4 914 ISO_8859-4 ISO_8859-4:1988 cp914 csISOLatin4 ibm-914 ibm914 iso-ir-110 iso8859-4 iso8859_4 l4 latin4',
    'ISO_8859_5': 'ISO-8859-5 8859_5 915 ISO8859-5 ISO_8859-5 ISO_8859-5:1988 cp915 csISOLatinCyrillic cyrillic ibm-915 ibm915 iso-ir-144 iso8859_5',
    'ISO_8859_6': 'ISO-8859-6 1089 8859_6 ASMO-708 ECMA-114 ISO8859-6 ISO_8859-6 ISO_8859-6:1987 arabic cp1089 csISOLatinArabic ibm-1089 ibm1089 iso-ir-127 iso8859_6',
    'ISO_8859_7': 'ISO-8859-7 813 8859_7 ECMA-118 ELOT_928 ISO_8859-7 ISO_8859-7:1987 cp813 csISOLatinGreek greek greek8 ibm-813 ibm813 iso-ir-126 iso8859-7 iso8859_7 sun_eu_greek',
    'ISO_8859_8': 'ISO-8859-8 8859_8 916 ISO8859-8 ISO_8859-8 ISO_8859-8:1988 cp916 csISOLatinHebrew hebrew ibm-916 ibm916 iso-ir-138 iso8859_8',
    'ISO_8859_9': 'ISO-8859-9 8859_9 920 ISO8859-9 ISO_8859-9 ISO_8859-9:1989 cp920 csISOLatin5 ibm-920 ibm920 iso-ir-148 iso8859_9 l5 latin5',
    'KOI_8': 'KOI8-R cskoi8r koi8 koi8_r',
    'MS874': 'x-windows-874 ms-874 ms874 windows-874',
    'MacCentralEurope': 'x-MacCentralEurope MacCentralEurope',
    'MacCroatian': 'x-MacCroatian MacCroatian',
    'MacCyrillic': 'x-MacCyrillic MacCyrillic',
    'MacDingbat': 'x-MacDingbat MacDingbat',
    'MacGreek': 'x-MacGreek MacGreek',
    'MacIceland': 'x-MacIceland MacIceland',
    'MacRoman': 'x-MacRoman MacRoman',
    'MacRomania': 'x-MacRomania MacRomania',
    'MacSymbol': 'x-MacSymbol MacSymbol',
    'MacThai': 'x-MacThai MacThai',
    'MacTurkish': 'x-MacTurkish MacTurkish',
    'Windows1250': 'windows-1250 cp1250 cp5346',
    'Windows1251': 'windows-1251 ansi-1251 cp1251 cp5347',
    'Windows1252': 'windows-1252 cp1252 cp5348',
    'Windows1253': 'windows-1253 cp1253 cp5349',
    'Windows1254': 'windows-1254 cp1254 cp5350',
    'Windows1255': 'windows-1255 cp1255',
    'Windows1256': 'windows-1256 cp1256',
    'Windows1257': 'windows-1257 cp1257 cp5353',
    'Windows1258': 'windows-1258 cp1258',
    'UTF_16': 'UTF-16 UTF_16 utf16 unicode UnicodeBig',
    'UTF_16BE': 'UTF-16BE UTF_16BE X-UTF-16BE UTF16BE ISO-10646-UCS-2 UnicodeBigUnmarked',
    'UTF_16LE': 'UTF-16LE UTF_16LE X-UTF-16LE UTF16LE UnicodeLittleUnmarked',
    'UnicodeLittle': 'x-UTF-16LE-BOM UnicodeLittle',
}
for c in NAMES:
    p = 'gnu/java/nio/charset/%s.java' % c
    s = read(p)
    n = NAMES[c].split()
    s, k = re.subn(r'super\s*\("[^"]*",\s*new String\[\]\s*\{.*?\}\)', 'super("%s", new String[] { %s })' % (n[0], ', '.join('"%s"' % a for a in n[1:])), s, flags=re.S)
    assert k == 1, c
    if c in TABLES:
        a = s.index('{', s.index('lookup')) + 1
        b = s.index('};', a)
        t = re.findall(r'0x[0-9a-fA-F]+|\b\d+\b|NONE', re.sub(r'/\*.*?\*/|//[^\n]*', '', s[a:b], flags=re.S))
        assert len(t) == 256, c
        for x in TABLES[c].split():
            i, v = x.split(':')
            t[int(i, 16)] = 'NONE' if v == 'fffd' else '0x' + v
        s = s[:a] + '\n' + ', '.join(t) + '\n' + s[b:]
    write(p, s)
# Decoders and encoders of our own
for f in ('UTF_16Decoder', 'UTF_16Encoder', 'UTF_8Decoder', 'UTF_8Encoder'):
    with open(os.path.join(HERE, '..', 'classpath/gnu/java/nio/charset', f + '.java'), encoding='utf-8') as g:
        write('gnu/java/nio/charset/%s.java' % f, g.read())
p = 'gnu/java/nio/charset/UTF_8.java'
s = read(p)
s = s[:s.index('  private static final class Decoder')] + '}\n'
s = s.replace('new Decoder (this)', 'new UTF_8Decoder (this)').replace('new Encoder (this)', 'new UTF_8Encoder (this)')
write(p, s)
# The two halves of a pair are one character that they do not have
for c in ('ByteCharset', 'US_ASCII', 'ISO_8859_1'):
    p = 'gnu/java/nio/charset/%s.java' % c
    s, k = re.subn(r'(\n[ \t]*)return CoderResult\.unmappableForLength \(1\);', r'\1return ByteCharset.bad(in);', read(p))
    assert k == 1, c
    if c == 'ByteCharset':
        # of two bytes for the same character the last one counts, but not
        # for the line feed of EBCDIC (Cp424: 15 and 25)
        old = 'if (c != 0 && c < NONE)'
        assert old in s
        s = s.replace(old, 'if (c != 0 && c < NONE && (c != 10 || lookup[c] == 0))')
        s = s.replace('  char[] getLookupTable()\n', '''  /** At in begins a char that cannot be encoded */
  static CoderResult bad(CharBuffer in)
  {
    int i = in.position();
    char c = in.get(i);
    if (c < 0xD800 || c >= 0xE000)
      return CoderResult.unmappableForLength(1);
    if (c >= 0xDC00)
      return CoderResult.malformedForLength(1);
    if (in.remaining() < 2)
      return CoderResult.UNDERFLOW;
    char d = in.get(i + 1);
    return d >= 0xDC00 && d < 0xE000 ? CoderResult.unmappableForLength(2) : CoderResult.malformedForLength(1);
  }

  char[] getLookupTable()
''', 1)
    write(p, s)
patch('gnu/java/nio/charset/Cp424.java', [('    public Cp424()', '''    public boolean contains(java.nio.charset.Charset cs)
    {
        return cs instanceof Cp424;
    }

    public Cp424()''')])
# encode() and decode() begin with reset(), whatever was before
patch('java/nio/charset/CharsetEncoder.java', [('''    if (state != STATE_RESET)
      throw new IllegalStateException ();

    // REVIEW''', '''    reset ();

    // REVIEW''')])
patch('java/nio/charset/CharsetDecoder.java', [('''    if (state != STATE_RESET)
      throw new IllegalStateException ();

    // REVIEW''', '''    reset ();

    // REVIEW''')])
# canEncode() never tried it
patch('java/nio/charset/CharsetEncoder.java', [('''          onUnmappableCharacter (CodingErrorAction.REPORT);
''', '''          onUnmappableCharacter (CodingErrorAction.REPORT);
        encode (cb);
'''), ('''    finally
      {
''', '''    finally
      {
        reset ();
'''),
])
drop('gnu/java/nio/charset/EncodingHelper.java')
# Channels and readers with them (our own)
for f in ('java/nio/channels/Channels', 'gnu/java/nio/ChannelInputStream', 'gnu/java/nio/ChannelOutputStream',
          'gnu/java/nio/ChannelReader', 'gnu/java/nio/ChannelWriter', 'gnu/java/nio/InputStreamChannel',
          'gnu/java/nio/OutputStreamChannel', 'gnu/java/io/decode/DecoderCharset', 'gnu/java/io/encode/EncoderCharset'):
    roots.append(os.path.join(HERE, '..', 'classpath', f + '.java'))
patch('java/nio/charset/spi/CharsetProvider.java', [('\n        || this instanceof gnu.java.nio.charset.iconv.IconvProvider', '')])
# The interfaces for databases (drivers come with the programs)
take('java/sql', root=True)
patch('java/sql/DriverManager.java', [('"No driver found for " + url)', '"No suitable driver found for " + url, "08001")')])
take('javax/sql', root=True)
if os.path.exists(os.path.join(SRC, 'javax/sql/XAConnection.java')):
    drop('javax/sql/XAConnection.java', 'javax/sql/XADataSource.java')

# ----- https -----
# The classes of 0.12 for programs; the work is done by de.jamiga.ssl with
# javassl.library, and by gnu.java.net.protocol.https.
for d in ('javax/net', 'javax/net/ssl', 'javax/security/cert'):
    take(d, src=OLD, root=True)
for d in ('de/jamiga/ssl', 'gnu/java/net/protocol/https', 'gnu/java/net/protocol/ftp', 'gnu/java/net/protocol/mailto'):
    roots.extend(os.path.join(OWN, d, f) for f in sorted(os.listdir(os.path.join(OWN, d))))
# The default comes from JAmiga, without all the factories
cut('javax/net/ssl/SSLSocketFactory.java', '    if (context == null)\n', '  }\n\n  // Abstract methods.',
    '    return de.jamiga.ssl.TlsContext.getDefault().getSocketFactory();\n')
cut('javax/net/ssl/SSLSocketFactory.java', '  private static SSLContext context;\n', '\n')
# It is made when it is first needed, not with the class
patch('javax/net/ssl/HttpsURLConnection.java', [
    ('''    try
      {
        defaultFactory = (SSLSocketFactory) SSLSocketFactory.getDefault();
      }
    catch (Throwable t)
      {
        t.printStackTrace();
      }
''', ''),
    ('  public static SSLSocketFactory getDefaultSSLSocketFactory()\n  {\n',
     '  public static synchronized SSLSocketFactory getDefaultSSLSocketFactory()\n  {\n'
     '    if (defaultFactory == null)\n      defaultFactory = (SSLSocketFactory) SSLSocketFactory.getDefault();\n'),
    ('    factory = defaultFactory;\n', ''),
    ('    return factory;\n', '    if (factory == null)\n      factory = getDefaultSSLSocketFactory();\n    return factory;\n'),
])
for c in ('Trust', 'Key'):
    patch('javax/net/ssl/%sManagerFactory.java' % c, [('DEFAULT_ALGORITHM = "JessieX509"', 'DEFAULT_ALGORITHM = ' + ('"PKIX"' if c == 'Trust' else '"SunX509"'))])

# ----- javax.crypto -----
# All of it is JAmiga's own, with javacrypto.library: 0.12 has only the
# classes for programs, without a provider, and with many errors
for d in ('javax/crypto', 'javax/crypto/spec', 'javax/crypto/interfaces', 'de/jamiga/crypto', 'com/sun/crypto/provider'):
    roots.extend(os.path.join(OWN, d, f) for f in sorted(os.listdir(os.path.join(OWN, d))) if f.endswith('.java'))

if AWT:
    for d in ('java/beans', 'java/beans/beancontext', 'gnu/java/beans', 'gnu/java/beans/editors', 'gnu/java/beans/decoder',
              'gnu/java/beans/encoder', 'gnu/java/beans/encoder/elements'):
        take(d, root=True)
    drop('gnu/java/beans/encoder/StAXWriter.java')
    for f in ('ArrayHelper', 'ClassHelper'):
        take('gnu/java/lang/%s.java' % f)
    take('gnu/java/io/ClassLoaderObjectInputStream.java')
    for d in ('gnu/java/beans/encoder', 'gnu/java/beans/encoder/elements'):
        for f in os.listdir(os.path.join(SRC, d)):
            name = d + '/' + f
            if f.endswith('.java'):
                write(name, re.sub(r'\b(Byte|Short|Integer|Long|Float|Double)\.valueOf\(', r'new \1(', read(name)))
    patch('gnu/java/beans/encoder/ScanEngine.java', [('new StAXWriter(', 'new PlainWriter(')])
    # Properties are bound if there are events for their changes
    patch('gnu/java/beans/BeanInfoEmbryo.java', [
        ('			i++;\n		}\n\n		EventSetDescriptor[]',
         '			if (events.containsKey("propertyChange"))\n				Aproperties[i].setBound(true);\n'
         '			i++;\n		}\n\n		EventSetDescriptor[]'),
    ])
    # No such constructor in 1.4
    name = 'java/beans/beancontext/BeanContextSupport.java'
    s, n = re.subn(r'throw new IllegalStateException\(("[^;]*?), (\w+)\);',
                   r'throw (IllegalStateException) new IllegalStateException(\1).initCause(\2);', read(name))
    assert n == 2
    write(name, s)

# ----- printing -----

# The interfaces and attributes come from 0.92; what finds printers and
# prints is JAmiga's own (classpath/java/awt/print, classpath/javax/print,
# classpath/de/jamiga/print, with javaprint.library)
if AWT:
    for d in ('java/awt/print', 'javax/print', 'javax/print/event', 'javax/print/attribute', 'javax/print/attribute/standard'):
        take(d, root=True)
    for d in ('java/awt/print', 'javax/print', 'de/jamiga/print'):
        for f in sorted(os.listdir(os.path.join(OWN, d))):
            if f.endswith('.java'):
                if not d.startswith('de/'):
                    drop(d + '/' + f)
                roots.append(os.path.join(OWN, d, f))
    drop('java/awt/print/NoPrinterJob.java')
    patch('javax/print/DocFlavor.java', [
        ('Charset.defaultCharset().name()', 'System.getProperty("file.encoding", "ISO-8859-1")'),
        ('import java.nio.charset.Charset;\n', ''),
    ])
    # The nearest size: 8.5 inches were 8, and names of paper come before those of drawings
    patch('javax/print/attribute/standard/MediaSize.java', [
        ('size.getMediaSizeName().equals(media)', 'media.equals(size.getMediaSizeName())'),
        ('(int) x * units', 'Math.round(x * units)'),
        ('(int) y * units', 'Math.round(y * units)'),
        ('      tmp = MediaSize.Engineering.A;\n      tmp = MediaSize.NA.LEGAL;\n', '      tmp = MediaSize.NA.LEGAL;\n      tmp = MediaSize.Engineering.A;\n'),
    ])
    # An object of a class that implements the interface is right, too
    cut('javax/print/SimpleDoc.java', '    if (! (printData.getClass()', '      {\n        throw new Ill', '''    boolean fits;
    try
      {
        fits = Class.forName(flavor.getRepresentationClassName()).isInstance(printData);
      }
    catch (ClassNotFoundException e)
      {
        throw new IllegalArgumentException("unknown representation class");
      }
    if (! fits)
''')

# ----- javax.imageio -----

# The readers, writers, streams, the registry and the metadata are JAmiga's
# own (classpath/javax/imageio, classpath/de/jamiga/imageio): those of 0.92
# are either missing or wrong. The interfaces and what is simple come from
# there.
if AWT:
    for r, d, fs in os.walk(os.path.join(OWN, 'javax/imageio')):
        roots += [os.path.join(r, f) for f in fs if f.endswith('.java')]
    roots.append(os.path.join(OWN, 'de/jamiga/imageio/Formats.java'))
    I = 'javax/imageio/'

    def imageio(d, names):
        for f in names.split():
            assert not os.path.exists(os.path.join(OWN, I + d + f + '.java')), f
            take(I + d + f + '.java', root=True)

    imageio('', 'IIOException IIOImage IIOParamController ImageReader ImageWriter ImageWriteParam ImageTranscoder')
    imageio('metadata/', 'IIOMetadataFormat IIOMetadataController IIOInvalidTreeException')
    imageio('spi/', 'IIOServiceProvider ImageInputStreamSpi ImageOutputStreamSpi ImageReaderSpi ImageReaderWriterSpi '
            'ImageTranscoderSpi ImageWriterSpi RegisterableService ServiceRegistry')
    imageio('stream/', 'IIOByteBuffer ImageInputStream ImageOutputStream')
    for d in ('event', 'plugins/jpeg', 'plugins/bmp'):
        take(I + d, root=True)

    def body(name, method, new):
        """Replaces what is between the braces of a method, which starts with this text"""
        s = read(name)
        assert s.count(method) == 1, (name, s.count(method), method)
        a = s.index('\n  {\n', s.index(method)) + 5
        write(name, s[:a] + new + s[s.index('\n  }\n', a) + 1:])

    R = I + 'ImageReader.java'
    body(R, '  public float getAspectRatio(', '    return (float) getWidth(imageIndex) / getHeight(imageIndex);\n')
    patch(R, [
        ('''    Class[] okClasses = originatingProvider.getInputTypes();
    if (okClasses == null)
''', '''    Class[] okClasses = input == null || originatingProvider == null ? null : originatingProvider.getInputTypes();
    if (input == null)
      {
        // Takes the last one away
      }
    else if (okClasses == null)
'''),
    ])
    body(R, '  protected static void checkReadParamBandSettings(', '''\
    int[] srcBands = param == null ? null : param.getSourceBands();
    int[] dstBands = param == null ? null : param.getDestinationBands();
    if ((srcBands == null ? numSrcBands : srcBands.length) != (dstBands == null ? numDstBands : dstBands.length))
      throw new IllegalArgumentException("ImageReadParam num source & dest bands differ!");
    for (int i = 0; srcBands != null && i < srcBands.length; i++)
      if (srcBands[i] >= numSrcBands)
        throw new IllegalArgumentException("ImageReadParam source bands contains a value >= the number of source bands!");
    for (int i = 0; dstBands != null && i < dstBands.length; i++)
      if (dstBands[i] >= numDstBands)
        throw new IllegalArgumentException("ImageReadParam dest bands contains a value >= the number of dest bands!");
''')
    body(R, '  protected static void computeRegions (', '''\
    if (srcRegion == null)
      throw new IllegalArgumentException("srcRegion == null!");
    if (destRegion == null)
      throw new IllegalArgumentException("destRegion == null!");
    // What is wanted of the picture
    srcRegion.setBounds(getSourceRegion(param, srcWidth, srcHeight));
    int stepX = 1, stepY = 1, x = 0, y = 0;
    if (param != null)
      {
        stepX = param.getSourceXSubsampling();
        stepY = param.getSourceYSubsampling();
        x = param.getDestinationOffset().x;
        y = param.getDestinationOffset().y;
      }
    // What would be left of the image or above it
    if (x < 0)
      {
        srcRegion.x -= x * stepX;
        srcRegion.width += x * stepX;
        x = 0;
      }
    if (y < 0)
      {
        srcRegion.y -= y * stepY;
        srcRegion.height += y * stepY;
        y = 0;
      }
    destRegion.setBounds(x, y, (srcRegion.width + stepX - 1) / stepX, (srcRegion.height + stepY - 1) / stepY);
    if (image != null)
      {
        int beyond = x + destRegion.width - image.getWidth();
        if (beyond > 0)
          {
            destRegion.width -= beyond;
            srcRegion.width -= beyond * stepX;
          }
        beyond = y + destRegion.height - image.getHeight();
        if (beyond > 0)
          {
            destRegion.height -= beyond;
            srcRegion.height -= beyond * stepY;
          }
      }
    if (srcRegion.isEmpty() || destRegion.isEmpty())
      throw new IllegalArgumentException("Empty region!");
''')
    body(R, '  protected static BufferedImage getDestination (', '''\
    if (imageTypes == null || !imageTypes.hasNext())
      throw new IllegalArgumentException("imageTypes null or empty!");
    if ((long) width * height > Integer.MAX_VALUE)
      throw new IllegalArgumentException("width*height > Integer.MAX_VALUE!");
    ImageTypeSpecifier type = null;
    if (param != null)
      {
        if (param.getDestination() != null)
          return param.getDestination();
        type = param.getDestinationType();
      }
    if (type == null)
      {
        Object o = imageTypes.next();
        if (!(o instanceof ImageTypeSpecifier))
          throw new IllegalArgumentException("Non-ImageTypeSpecifier retrieved from imageTypes!");
        type = (ImageTypeSpecifier) o;
      }
    else
      {
        boolean found = false;
        while (!found && imageTypes.hasNext())
          found = type.equals(imageTypes.next());
        if (!found)
          throw new IIOException("Destination type from ImageReadParam does not match!");
      }
    Rectangle srcRegion = new Rectangle(), destRegion = new Rectangle();
    computeRegions(param, width, height, null, srcRegion, destRegion);
    return type.createBufferedImage(destRegion.x + destRegion.width, destRegion.y + destRegion.height);
''')
    body(R, '  protected static Rectangle getSourceRegion (', '''\
    Rectangle region = new Rectangle(0, 0, srcWidth, srcHeight);
    if (param != null)
      {
        if (param.getSourceRegion() != null)
          region = region.intersection(param.getSourceRegion());
        int x = param.getSubsamplingXOffset(), y = param.getSubsamplingYOffset();
        region = new Rectangle(region.x + x, region.y + y, region.width - x, region.height - y);
      }
    return region;
''')
    body(R, '  public IIOImage readAll (int', '''\
    if (imageIndex < getMinIndex())
      throw new IndexOutOfBoundsException("imageIndex < getMinIndex()!");
    BufferedImage image = read(imageIndex, param);
    ArrayList thumbnails = null;
    for (int i = 0; i < getNumThumbnails(imageIndex); i++)
      {
        if (thumbnails == null)
          thumbnails = new ArrayList();
        thumbnails.add(readThumbnail(imageIndex, i));
      }
    return new IIOImage(image, thumbnails, getImageMetadata(imageIndex));
''')
    body(R, '  public Iterator readAll (Iterator', '''\
    if (params == null)
      throw new IllegalArgumentException("params == null!");
    ArrayList l = new ArrayList();
    int index = getMinIndex();
    processSequenceStarted(index);
    while (params.hasNext())
      {
        Object param = params.next();
        if (param != null && !(param instanceof ImageReadParam))
          throw new IllegalArgumentException("Non-ImageReadParam supplied as part of params!");
        IIOImage image;
        try
          {
            image = readAll(index, (ImageReadParam) param);
          }
        catch (IndexOutOfBoundsException e)
          {
            break;
          }
        index++;
        l.add(image);
      }
    processSequenceComplete();
    return l.iterator();
''')

    W = I + 'ImageWriter.java'
    body(W, '  public void removeAllIIOWriteWarningListeners(', '    warningListeners = null;\n')
    body(W, '  public void removeAllIIOWriteProgressListeners(', '    progressListeners = null;\n')
    patch(W, [
        ('    if (canReplacePixels(imageIndex))\n', '    if (!canReplacePixels(imageIndex))\n'),
        ('	if (! found)\n	  throw new IllegalArgumentException("output type not available");',
         '	if (! found && (types != null || !(output instanceof javax.imageio.stream.ImageOutputStream)))\n'
         '	  throw new IllegalArgumentException("Illegal output type!");'),
    ])

    patch(I + 'ImageWriteParam.java', [
        ('  protected float compressionQuality;\n', '  protected float compressionQuality = 1.0F;\n'),
        ('    if (compressionType == null)\n      this.compressionType = null;\n',
         '    if (compressionType == null)\n      {\n        this.compressionType = null;\n        return;\n      }\n'),
        ('	&& tileGridXOffset != 0\n	&& tileGridYOffset != 0)', '	&& (tileGridXOffset != 0 || tileGridYOffset != 0))'),
        ('    if (tileWidth < 0 || tileHeight < 0)\n      throw new IllegalArgumentException("negative tile dimension");',
         '    if (tileWidth <= 0 || tileHeight <= 0)\n      throw new IllegalArgumentException("tile dimensions are <= 0!");'),
        ('    progressiveMode = mode;\n', '    if (mode == MODE_EXPLICIT)\n'
         '      throw new IllegalArgumentException("mode == MODE_EXPLICIT!");\n    progressiveMode = mode;\n'),
        ('    tilingMode = mode;\n', '    tilingMode = mode;\n    if (mode == MODE_EXPLICIT)\n      unsetTiling();\n'),
        ('    tileGridYOffset = 0;\n', '    tileGridYOffset = 0;\n    tilingSet = false;\n'),
        ('  protected int tilingMode;\n', '  protected int tilingMode = MODE_COPY_FROM_METADATA;\n'),
    ])
    # Only what JAmiga's writer can do
    patch(I + 'plugins/bmp/BMPImageWriteParam.java', [('new String[4]', 'new String[1]')] +
          [('    compressionTypes[%s] = %s;\n' % t, '') for t in (('BI_RLE8', 'rle8'), ('BI_RLE4', 'rle4'), ('BI_BITFIELDS', 'bitfields'))])
    P = I + 'plugins/jpeg/JPEGImageWriteParam.java'
    s = read(P)
    a = s.index('    // Get localized compression type')
    s = s[:a] + s[s.index('    // Initialize inherited', a):]
    s = re.sub(r'(  /\*\*(?:(?!\*/).)*?\*/\s*)?  private ResourceBundle messages;\n', '', s, flags=re.S)
    for key, text in (('types.jpeg', 'JPEG'), ('minimum', 'Low quality'), ('default', 'Medium quality'), ('maximum', 'High quality')):
        assert 'messages.getString("compression.%s")' % key in s
        s = s.replace('messages.getString("compression.%s")' % key, '"%s"' % text)
    # (one more than there are names: from where to where)
    old = 'new float[] { 0.05f, 0.75f, 0.95f }'
    assert old in s
    write(P, s.replace(old, 'new float[] { 0, 0.3f, 0.75f, 1 }'))

    # Providers of the same class replace each other. Those of programs are
    # found as for javax.sound
    P = I + 'spi/ServiceRegistry.java'
    patch(P, [
        ('import gnu.classpath.ServiceFactory;\n', ''),
        ('    provs.add(provider);\n', '''\
    for (Iterator i = provs.iterator(); i.hasNext();)
      {
        Object old = i.next();
        if (old.getClass() != provider.getClass())
          continue;
        i.remove();
        if (old instanceof RegisterableService)
          ((RegisterableService) old).onDeregistration(this, category);
        result = false;
        break;
      }
    provs.add(provider);
'''),
        ('    else\n      result = false;\n', '    else\n      result = true;\n'),
        ('    return ServiceFactory.lookupProviders(spi, loader);\n',
         '    if (spi == null)\n      throw new IllegalArgumentException("providerClass == null!");\n'
         '    return de.jamiga.sound.Providers.search(spi).iterator();\n'),
        ('    return ServiceFactory.lookupProviders(spi);\n', '    return lookupProviders(spi, null);\n'),
    ])
    # There may be no other formats
    patch(I + 'spi/ImageReaderWriterSpi.java', [('i < extraNames.length', 'extraNames != null && i < extraNames.length', 2)])
    s = read(I + 'spi/ImageReaderWriterSpi.java')
    for f in ('suffixes', 'MIMETypes', 'extraStreamMetadataFormatNames', 'extraImageMetadataFormatNames'):
        s, n = re.subn(r'    return %s;' % f, '    return %s == null ? null : (String[]) %s.clone();' % (f, f), s)
        assert n == 1, f
    write(I + 'spi/ImageReaderWriterSpi.java', s)

# ----- java.rmi -----

# The interfaces and exceptions come from 0.92. What does the work is JAmiga's
# own (de.jamiga.rmi and the classes in classpath/java/rmi): the server of 0.92
# called the wrong object when two were exported, never freed an object and
# never let the VM end.
for d in ('java/rmi', 'java/rmi/registry', 'java/rmi/server', 'java/rmi/dgc', 'java/rmi/activation'):
    take(d, root=True)
    for f in sorted(os.listdir(os.path.join(OWN, d))):
        if f.endswith('.java'):
            if os.path.exists(os.path.join(SRC, d, f)):
                drop(d + '/' + f)
            roots.append(os.path.join(OWN, d, f))
# (loaded by name)
for f in ('Loader', 'RegistryImpl', 'UnicastRef2', 'UnicastServerRef2', 'Rmic', 'Rmid'):
    roots.append(os.path.join(OWN, 'de/jamiga/rmi/%s.java' % f))
patch('java/rmi/RemoteException.java', [('"; nested exception is:\\n\\t"', '"; nested exception is: \\n\\t"', 2)])
patch('java/rmi/activation/ActivationException.java', [('"; nested exception is:\\n\\t"', '"; nested exception is: \\n\\t"', 2)])
# The names of the fields as the JDK writes them
patch('java/rmi/activation/ActivationDesc.java', [
    ('ActivationGroupID groupid;', 'ActivationGroupID groupID;'), ('String classname;', 'String className;'),
    ('this.groupid = groupID;', 'this.groupID = groupID;'), ('this.classname = className;', 'this.className = className;'),
    ('return groupid;', 'return groupID;'), ('return classname;', 'return className;'),
    ('eq(groupid, that.groupid)', 'eq(groupID, that.groupID)'), ('eq(classname, that.classname)', 'eq(className, that.className)'),
    ('hash(groupid) ^ hash(classname)', 'hash(groupID) ^ hash(className)'),
    ('ActivationGroup.currentGroupID()', 'ActivationGroup.groupID()', 2)])
patch('java/rmi/activation/ActivationGroupDesc.java', [('this(DefaultActivationGroup.class.getName(), null,', 'this(null, null,'),
    ('import gnu.java.rmi.activation.DefaultActivationGroup;\n', '')])
# As in the JDK, and without asking the TCP/IP stack for a name
cut('java/rmi/server/UID.java', '    int hostIpHash;\n', '  }\n  \n    /**', '''    return new Object().hashCode() ^ (int) (System.currentTimeMillis() * 0x9E3779B1L)
           ^ (int) Runtime.getRuntime().freeMemory();
''')
cut('java/rmi/server/UID.java', '    int max = Character.MAX_RADIX;\n', None, '''    return Integer.toString(unique, 16) + ":" + Long.toString(time, 16) + ":"
           + Integer.toString(count, 16);
  }
''')
patch('java/rmi/server/UID.java', [('    unique = wellKnownId;\n', '    count = wellKnownId;\n')])
patch('java/rmi/server/ObjID.java', [
    ('    return (objNum + ":" + space);\n',
     '    return "[" + (space.equals(new UID((short) 0)) ? "0:0:0" : space.toString()) + ", " + objNum + "]";\n')])

roots.append(os.path.join(OWN, 'javax/rmi/PortableRemoteObject.java'))
# javax.naming for the names in a registry
if AWT:
    for f in ('rmi/registry/RegistryContextFactory', 'rmi/registry/ReferenceWrapper', 'rmi/registry/ReferenceWrapper_Stub', 'url/rmi/rmiURLContextFactory'):
        roots.append(os.path.join(OWN, 'com/sun/jndi/%s.java' % f))

# ----- javax.naming -----

# With JAmiga's own LDAP provider (classpath/de/jamiga/ldap). What was too
# different from the JDK is JAmiga's own, too (classpath/javax/naming).
for d in ('javax/naming', 'javax/naming/directory', 'javax/naming/event', 'javax/naming/ldap', 'javax/naming/spi'):
    take(d, root=True)
    for f in sorted(os.listdir(os.path.join(OWN, d))) if os.path.isdir(os.path.join(OWN, d)) else ():
        if f.endswith('.java'):
            if os.path.exists(os.path.join(SRC, d, f)):
                drop(d + '/' + f)
            roots.append(os.path.join(OWN, d, f))
# Loaded by name
for f in ('ldap/LdapCtxFactory', 'url/ldap/ldapURLContextFactory', 'url/ldaps/ldapsURLContextFactory'):
    roots.append(os.path.join(OWN, 'com/sun/jndi/%s.java' % f))
N = 'javax/naming/'
patch(N + 'NameClassPair.java', [('return name + ":" + className;', 'return (isRel ? "" : "(not relative)") + name + ": " + getClassName();')])
patch(N + 'Binding.java', [('boundObj.toString ()', 'boundObj')])
patch(N + 'directory/SearchResult.java', [('attrs.toString()', 'attrs')])
patch(N + 'directory/ModificationItem.java', [
    ('return "mod_op=" + mod_op + ":" + "attr=" + attr.toString();',
     'return (mod_op == DirContext.ADD_ATTRIBUTE ? "Add" : mod_op == DirContext.REPLACE_ATTRIBUTE ? "Replace" : "Remove")\n'
     '      + " attribute: " + attr;')])
patch(N + 'directory/AttributeModificationException.java', [
    ('return super.toString () + ": " + unexecs[0].toString ();',
     'return super.toString () + (unexecs == null || unexecs.length == 0 ? ""\n'
     '      : "First unexecuted modification: " + unexecs[0]);')])
patch(N + 'RefAddr.java', [('return "[RefAddr type: " + getType() + " content: " + getContent() + \']\';',
                            'return "Type: " + getType() + "\\nContent: " + getContent() + "\\n";')])
cut(N + 'BinaryRefAddr.java', '    StringBuffer sb = new StringBuffer("[RefAddr', '    return sb.toString();', """\
    StringBuffer sb = new StringBuffer("Address Type: " + getType() + "\\nAddressContents: ");
    byte[] b = (byte[]) getContent();
    for (int i=0; i < b.length && i < 32; i++)
      sb.append(Integer.toHexString(b[i])).append(' ');
    if (b.length >= 32)
      sb.append(" ...\\n");
""")
cut(N + 'Reference.java', '    String x = getClass ().toString () + "[";', None, """\
    StringBuffer b = new StringBuffer("Reference Class Name: " + className + "\\n");
    for (int i = 0; i < addrs.size (); ++i)
      b.append (addrs.get (i));
    return b.toString ();
  }
""")
patch(N + 'BinaryRefAddr.java', [('result = result^b[i];', 'result += b[i];')])
patch(N + 'Reference.java', [('int h = 0;', 'int h = className == null ? 0 : className.hashCode ();')])
patch(N + 'LinkRef.java', [
    ('super ("LinkRef", ', 'super (LinkRef.class.getName (), '),
    ('    StringRefAddr sra = (StringRefAddr) get (0);\n', """\
    RefAddr sra = LinkRef.class.getName ().equals (className) ? get ("LinkAddress") : null;
    if (! (sra instanceof StringRefAddr))
      throw new MalformedLinkException ();
"""),
])
patch(N + 'CannotProceedException.java', [('(Name) newName.clone()', 'newName == null ? null : (Name) newName.clone()')])
# The class of the program, and no NullPointerException without a list
patch(N + 'ldap/ControlFactory.java', [
    ('    String path = (String) env.get (LdapContext.CONTROL_FACTORIES);\n',
     '    String path = env == null ? null : (String) env.get (LdapContext.CONTROL_FACTORIES);\n'),
    ('    if (path == null)\n      path = path2;\n', '    if (path == null || path.equals (path2))\n      path = path2;\n'),
    ('    StringTokenizer tokens', '    if (path == null)\n      return control;\n\n    StringTokenizer tokens'),
    ('Class.forName (name)', 'Class.forName (name, true, Thread.currentThread ().getContextClassLoader ())'),
])

print('\n'.join(roots))
