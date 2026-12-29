/*
 * IIOMetadata.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package javax.imageio.metadata;

import java.util.ArrayList;
import org.w3c.dom.Node;

/** What a file says about a picture besides its pixels, as a tree */
public abstract class IIOMetadata {
    protected boolean standardFormatSupported;
    protected String nativeMetadataFormatName;
    protected String nativeMetadataFormatClassName;
    protected String[] extraMetadataFormatNames;
    protected String[] extraMetadataFormatClassNames;
    protected IIOMetadataController defaultController;
    protected IIOMetadataController controller;

    protected IIOMetadata() {}

    protected IIOMetadata(boolean standard, String nativeName, String nativeClass, String[] extraNames, String[] extraClasses) {
        standardFormatSupported = standard;
        nativeMetadataFormatName = nativeName;
        nativeMetadataFormatClassName = nativeClass;
        if(extraNames != null) {
            if(extraNames.length == 0) throw new IllegalArgumentException("extraMetadataFormatNames.length == 0!");
            if(extraClasses == null) throw new IllegalArgumentException("extraMetadataFormatNames != null && extraMetadataFormatClassNames == null!");
            if(extraClasses.length != extraNames.length)
                throw new IllegalArgumentException("extraMetadataFormatClassNames.length != extraMetadataFormatNames.length!");
            extraMetadataFormatNames = (String[])extraNames.clone();
            extraMetadataFormatClassNames = (String[])extraClasses.clone();
        }
        else if(extraClasses != null)
            throw new IllegalArgumentException("extraMetadataFormatNames == null && extraMetadataFormatClassNames != null!");
    }

    public boolean isStandardMetadataFormatSupported() {
        return standardFormatSupported;
    }

    public abstract boolean isReadOnly();

    public String getNativeMetadataFormatName() {
        return nativeMetadataFormatName;
    }

    public String[] getExtraMetadataFormatNames() {
        return extraMetadataFormatNames == null ? null : (String[])extraMetadataFormatNames.clone();
    }

    /** The native one first, then the standard one; null when there is none */
    public String[] getMetadataFormatNames() {
        ArrayList names = new ArrayList();
        if(getNativeMetadataFormatName() != null) names.add(getNativeMetadataFormatName());
        if(isStandardMetadataFormatSupported()) names.add(IIOMetadataFormatImpl.standardMetadataFormatName);
        String[] extra = getExtraMetadataFormatNames();
        for(int i = 0; extra != null && i < extra.length; i++) names.add(extra[i]);
        return names.isEmpty() ? null : (String[])names.toArray(new String[names.size()]);
    }

    public IIOMetadataFormat getMetadataFormat(String formatName) {
        if(formatName == null) throw new IllegalArgumentException("formatName == null!");
        if(standardFormatSupported && formatName.equals(IIOMetadataFormatImpl.standardMetadataFormatName))
            return IIOMetadataFormatImpl.getStandardFormatInstance();
        String name = null;
        boolean known = formatName.equals(nativeMetadataFormatName);
        if(known) name = nativeMetadataFormatClassName;
        for(int i = 0; !known && extraMetadataFormatNames != null && i < extraMetadataFormatNames.length; i++) {
            if(!formatName.equals(extraMetadataFormatNames[i])) continue;
            known = true;
            name = extraMetadataFormatClassNames[i];
        }
        if(!known) throw new IllegalArgumentException("Unsupported format name");
        try {
            Class c;
            try {
                c = Class.forName(name, true, getClass().getClassLoader());
            }
            catch(ClassNotFoundException e) {
                c = Class.forName(name, true, Thread.currentThread().getContextClassLoader());
            }
            return (IIOMetadataFormat)c.getMethod("getInstance", null).invoke(null, null);
        }
        catch(Exception e) {
            throw (RuntimeException)new IllegalStateException("Can't obtain format").initCause(e);
        }
    }

    public abstract Node getAsTree(String formatName);

    public abstract void mergeTree(String formatName, Node root) throws IIOInvalidTreeException;

    public void setFromTree(String formatName, Node root) throws IIOInvalidTreeException {
        reset();
        mergeTree(formatName, root);
    }

    public abstract void reset();

    /* ----- the standard format ----- */

    protected IIOMetadataNode getStandardChromaNode() {
        return null;
    }

    protected IIOMetadataNode getStandardCompressionNode() {
        return null;
    }

    protected IIOMetadataNode getStandardDataNode() {
        return null;
    }

    protected IIOMetadataNode getStandardDimensionNode() {
        return null;
    }

    protected IIOMetadataNode getStandardDocumentNode() {
        return null;
    }

    protected IIOMetadataNode getStandardTextNode() {
        return null;
    }

    protected IIOMetadataNode getStandardTileNode() {
        return null;
    }

    protected IIOMetadataNode getStandardTransparencyNode() {
        return null;
    }

    protected final IIOMetadataNode getStandardTree() {
        IIOMetadataNode root = new IIOMetadataNode(IIOMetadataFormatImpl.standardMetadataFormatName);
        IIOMetadataNode[] nodes = {
            getStandardChromaNode(), getStandardCompressionNode(), getStandardDataNode(), getStandardDimensionNode(),
            getStandardDocumentNode(), getStandardTextNode(), getStandardTileNode(), getStandardTransparencyNode()
        };
        for(int i = 0; i < nodes.length; i++) if(nodes[i] != null) root.appendChild(nodes[i]);
        return root;
    }

    /* ----- the controller ----- */

    public void setController(IIOMetadataController c) {
        controller = c;
    }

    public IIOMetadataController getController() {
        return controller;
    }

    public IIOMetadataController getDefaultController() {
        return defaultController;
    }

    public boolean hasController() {
        return getController() != null;
    }

    public boolean activateController() {
        if(!hasController()) throw new IllegalStateException("hasController() == false!");
        return getController().activate(this);
    }
}
