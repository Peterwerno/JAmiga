/*
 * IIOMetadataNode.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package javax.imageio.metadata;

import java.util.ArrayList;
import org.w3c.dom.Attr;
import org.w3c.dom.DOMException;
import org.w3c.dom.Document;
import org.w3c.dom.Element;
import org.w3c.dom.NamedNodeMap;
import org.w3c.dom.Node;
import org.w3c.dom.NodeList;
import org.w3c.dom.TypeInfo;
import org.w3c.dom.UserDataHandler;

/**
 * A node of a metadata tree: an element with attributes, children of the
 * same class, and an object of any kind
 */
public class IIOMetadataNode implements Element, NodeList {
    private String name;
    private String value;
    private Object userObject;
    private IIOMetadataNode parent;
    private ArrayList children;
    /** In the order in which they were set */
    private ArrayList attributes;

    public IIOMetadataNode() {}

    public IIOMetadataNode(String nodeName) {
        name = nodeName;
    }

    private static DOMException error(short code, String text) {
        return new DOMException(code, text);
    }

    /** An attribute */
    private static class Attribute extends IIOMetadataNode implements Attr {
        IIOMetadataNode owner;

        Attribute(IIOMetadataNode owner, String name, String value) {
            super(name);
            this.owner = owner;
            super.value = value;
        }

        public String getName() {
            return getNodeName();
        }

        public short getNodeType() {
            return ATTRIBUTE_NODE;
        }

        public String getValue() {
            return super.value;
        }

        public void setValue(String s) {
            super.value = s;
        }

        public boolean getSpecified() {
            return true;
        }

        public Element getOwnerElement() {
            return owner;
        }

        public boolean isId() {
            return false;
        }
    }

    /** The attributes as a map that cannot be changed */
    private static class Attributes implements NamedNodeMap {
        private final IIOMetadataNode node;

        Attributes(IIOMetadataNode node) {
            this.node = node;
        }

        public int getLength() {
            return node.attributes == null ? 0 : node.attributes.size();
        }

        public Node item(int i) {
            return i < 0 || i >= getLength() ? null : (Node)node.attributes.get(i);
        }

        public Node getNamedItem(String name) {
            return node.find(name);
        }

        public Node getNamedItemNS(String uri, String name) {
            return node.find(name);
        }

        private Node readOnly() {
            throw error(DOMException.NO_MODIFICATION_ALLOWED_ERR, "This NamedNodeMap is read-only!");
        }

        public Node setNamedItem(Node n) {
            return readOnly();
        }

        public Node setNamedItemNS(Node n) {
            return readOnly();
        }

        public Node removeNamedItem(String name) {
            return readOnly();
        }

        public Node removeNamedItemNS(String uri, String name) {
            return readOnly();
        }
    }

    private static class Nodes implements NodeList {
        final ArrayList list = new ArrayList();

        public int getLength() {
            return list.size();
        }

        public Node item(int i) {
            return i < 0 || i >= list.size() ? null : (Node)list.get(i);
        }
    }

    /* ----- the object ----- */

    public Object getUserObject() {
        return userObject;
    }

    public void setUserObject(Object o) {
        userObject = o;
    }

    /* ----- Node ----- */

    public String getNodeName() {
        return name;
    }

    public String getNodeValue() {
        return value;
    }

    public void setNodeValue(String s) {
        value = s;
    }

    public short getNodeType() {
        return ELEMENT_NODE;
    }

    public Node getParentNode() {
        return parent;
    }

    public NodeList getChildNodes() {
        return this;
    }

    public Node getFirstChild() {
        return item(0);
    }

    public Node getLastChild() {
        return item(getLength() - 1);
    }

    private Node beside(int d) {
        if(parent == null) return null;
        for(int i = 0; i < parent.children.size(); i++) if(parent.children.get(i) == this) return parent.item(i + d);
        return null;
    }

    public Node getPreviousSibling() {
        return beside(-1);
    }

    public Node getNextSibling() {
        return beside(1);
    }

    public NamedNodeMap getAttributes() {
        return new Attributes(this);
    }

    /** There is none */
    public Document getOwnerDocument() {
        return null;
    }

    private int indexOf(Node child) {
        for(int i = 0; children != null && i < children.size(); i++) if(children.get(i) == child) return i;
        throw error(DOMException.NOT_FOUND_ERR, "Not a child of this node!");
    }

    private static IIOMetadataNode check(Node n) {
        if(n == null) throw new IllegalArgumentException("newChild == null!");
        if(!(n instanceof IIOMetadataNode)) throw error(DOMException.WRONG_DOCUMENT_ERR, "newChild not an IIOMetadataNode!");
        return (IIOMetadataNode)n;
    }

    public Node insertBefore(Node newChild, Node before) {
        IIOMetadataNode n = check(newChild);
        if(before != null) indexOf(before);
        if(n == before) return n;
        if(n.parent != null) n.parent.removeChild(n);
        if(children == null) children = new ArrayList(4);
        if(before == null) children.add(n);
        else children.add(indexOf(before), n);
        n.parent = this;
        return n;
    }

    public Node appendChild(Node newChild) {
        return insertBefore(newChild, null);
    }

    public Node replaceChild(Node newChild, Node oldChild) {
        IIOMetadataNode n = check(newChild);
        indexOf(oldChild);
        if(n == oldChild) return n;
        insertBefore(n, oldChild);
        return removeChild(oldChild);
    }

    public Node removeChild(Node oldChild) {
        if(!(oldChild instanceof IIOMetadataNode)) throw error(DOMException.NOT_FOUND_ERR, "Not a child of this node!");
        children.remove(indexOf(oldChild));
        ((IIOMetadataNode)oldChild).parent = null;
        return oldChild;
    }

    public boolean hasChildNodes() {
        return getLength() > 0;
    }

    /** The user object is the same in the copy */
    public Node cloneNode(boolean deep) {
        IIOMetadataNode n = new IIOMetadataNode(name);
        n.value = value;
        n.userObject = userObject;
        for(int i = 0; attributes != null && i < attributes.size(); i++) {
            Attribute a = (Attribute)attributes.get(i);
            n.setAttribute(a.getName(), a.getValue());
        }
        if(deep) for(int i = 0; i < getLength(); i++) n.appendChild(item(i).cloneNode(true));
        return n;
    }

    public void normalize() {}

    public boolean isSupported(String feature, String version) {
        return false;
    }

    public String getNamespaceURI() {
        return null;
    }

    public String getPrefix() {
        return null;
    }

    public void setPrefix(String prefix) {}

    public String getLocalName() {
        return name;
    }

    public boolean hasAttributes() {
        return attributes != null && !attributes.isEmpty();
    }

    /* ----- NodeList ----- */

    public int getLength() {
        return children == null ? 0 : children.size();
    }

    public Node item(int i) {
        return i < 0 || i >= getLength() ? null : (Node)children.get(i);
    }

    /* ----- Element ----- */

    public String getTagName() {
        return name;
    }

    private Attribute find(String name) {
        for(int i = 0; attributes != null && i < attributes.size(); i++) {
            Attribute a = (Attribute)attributes.get(i);
            if(a.getName().equals(name)) return a;
        }
        return null;
    }

    /** "" when there is no such attribute */
    public String getAttribute(String name) {
        Attribute a = find(name);
        return a == null ? "" : a.getValue();
    }

    public String getAttributeNS(String uri, String name) {
        return getAttribute(name);
    }

    public void setAttribute(String name, String value) {
        if(name == null) throw error(DOMException.INVALID_CHARACTER_ERR, "Attribute name is illegal!");
        // A new one goes to the end
        removeAttribute(name);
        if(attributes == null) attributes = new ArrayList(6);
        attributes.add(new Attribute(this, name, value));
    }

    public void setAttributeNS(String uri, String name, String value) {
        setAttribute(name, value);
    }

    public void removeAttribute(String name) {
        Attribute a = find(name);
        if(a == null) return;
        a.owner = null;
        for(int i = 0; i < attributes.size(); i++) if(attributes.get(i) == a) attributes.remove(i);
    }

    public void removeAttributeNS(String uri, String name) {
        removeAttribute(name);
    }

    public Attr getAttributeNode(String name) {
        return find(name);
    }

    public Attr getAttributeNodeNS(String uri, String name) {
        return find(name);
    }

    public Attr setAttributeNode(Attr a) {
        Element owner = a.getOwnerElement();
        if(owner == this) return null;
        if(owner != null) throw error(DOMException.INUSE_ATTRIBUTE_ERR, "Attribute is already in use");
        Attribute old = find(a.getName());
        setAttribute(a.getName(), a.getValue());
        if(a instanceof Attribute) {
            ((Attribute)a).owner = this;
            attributes.set(attributes.size() - 1, a);
        }
        return old;
    }

    public Attr setAttributeNodeNS(Attr a) {
        return setAttributeNode(a);
    }

    public Attr removeAttributeNode(Attr a) {
        if(find(a.getName()) != a) throw error(DOMException.NOT_FOUND_ERR, "No such attribute!");
        removeAttribute(a.getName());
        return a;
    }

    public boolean hasAttribute(String name) {
        return find(name) != null;
    }

    public boolean hasAttributeNS(String uri, String name) {
        return find(name) != null;
    }

    private void collect(String name, Nodes to) {
        if(name.equals("*") || name.equals(this.name)) to.list.add(this);
        for(int i = 0; i < getLength(); i++) ((IIOMetadataNode)item(i)).collect(name, to);
    }

    public NodeList getElementsByTagName(String name) {
        Nodes n = new Nodes();
        collect(name, n);
        return n;
    }

    public NodeList getElementsByTagNameNS(String uri, String name) {
        return getElementsByTagName(name);
    }

    /* ----- of later versions of DOM ----- */

    private static DOMException unsupported() {
        return error(DOMException.NOT_SUPPORTED_ERR, "Method not supported");
    }

    public TypeInfo getSchemaTypeInfo() {
        throw unsupported();
    }

    public void setIdAttribute(String name, boolean id) {
        throw unsupported();
    }

    public void setIdAttributeNS(String uri, String name, boolean id) {
        throw unsupported();
    }

    public void setIdAttributeNode(Attr a, boolean id) {
        throw unsupported();
    }

    public Object setUserData(String key, Object data, UserDataHandler handler) {
        throw unsupported();
    }

    public Object getUserData(String key) {
        throw unsupported();
    }

    public Object getFeature(String feature, String version) {
        throw unsupported();
    }

    public boolean isSameNode(Node n) {
        return n == this;
    }

    public boolean isEqualNode(Node n) {
        throw unsupported();
    }

    public String lookupNamespaceURI(String prefix) {
        throw unsupported();
    }

    public boolean isDefaultNamespace(String uri) {
        throw unsupported();
    }

    public String lookupPrefix(String uri) {
        throw unsupported();
    }

    public String getTextContent() {
        throw unsupported();
    }

    public void setTextContent(String s) {
        throw unsupported();
    }

    public short compareDocumentPosition(Node n) {
        throw unsupported();
    }

    public String getBaseURI() {
        throw unsupported();
    }
}
