/*
 * IIOMetadataFormatImpl.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package javax.imageio.metadata;

import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Locale;
import java.util.MissingResourceException;
import java.util.ResourceBundle;
import javax.imageio.ImageTypeSpecifier;

/** Describes which elements and attributes a metadata tree can have */
public abstract class IIOMetadataFormatImpl implements IIOMetadataFormat {
    public static final String standardMetadataFormatName = "javax_imageio_1.0";

    private static IIOMetadataFormat standard;

    private final String rootName;
    private final HashMap elements = new HashMap();
    private String resourceBaseName = getClass().getName() + "Resources";

    private static class Part {
        String name;
        int policy, min, max;
        final ArrayList children = new ArrayList();
        final ArrayList parents = new ArrayList();
        final ArrayList attributes = new ArrayList();
        Values object;
    }

    /** The values that an attribute or the object of an element can have */
    private static class Values {
        String name;
        int type, dataType;
        Class objectClass;
        boolean required;
        Object preset;
        List all;
        Comparable min, max;
        int listMin, listMax;
    }

    public IIOMetadataFormatImpl(String rootName, int childPolicy) {
        if(rootName == null) throw new IllegalArgumentException("rootName == null!");
        if(childPolicy < CHILD_POLICY_EMPTY || childPolicy > CHILD_POLICY_MAX || childPolicy == CHILD_POLICY_REPEAT)
            throw new IllegalArgumentException("Invalid value for childPolicy!");
        this.rootName = rootName;
        make(rootName, null, childPolicy, 0, 0);
    }

    public IIOMetadataFormatImpl(String rootName, int minChildren, int maxChildren) {
        if(rootName == null) throw new IllegalArgumentException("rootName == null!");
        checkRange(minChildren, maxChildren);
        this.rootName = rootName;
        make(rootName, null, CHILD_POLICY_REPEAT, minChildren, maxChildren);
    }

    private static void checkRange(int min, int max) {
        if(min < 0) throw new IllegalArgumentException("minChildren < 0!");
        if(min > max) throw new IllegalArgumentException("minChildren > maxChildren!");
    }

    private void make(String name, String parent, int policy, int min, int max) {
        Part p = new Part();
        p.name = name;
        p.policy = policy;
        p.min = min;
        p.max = max;
        if(parent != null) {
            part(parent).children.add(name);
            p.parents.add(parent);
        }
        elements.put(name, p);
    }

    private Part part(String name) {
        if(name == null) throw new IllegalArgumentException("element name is null!");
        Part p = (Part)elements.get(name);
        if(p == null) throw new IllegalArgumentException("No such element: " + name);
        return p;
    }

    private Values attribute(String element, String name) {
        Part p = part(element);
        if(name == null) throw new IllegalArgumentException("attrName == null!");
        for(int i = 0; i < p.attributes.size(); i++) {
            Values v = (Values)p.attributes.get(i);
            if(v.name.equals(name)) return v;
        }
        throw new IllegalArgumentException("No such attribute \"" + name + "\"!");
    }

    private Values object(String element) {
        Values v = part(element).object;
        if(v == null) throw new IllegalStateException("No object within element " + element + "!");
        return v;
    }

    /* ----- for subclasses ----- */

    protected void setResourceBaseName(String name) {
        if(name == null) throw new IllegalArgumentException("resourceBaseName == null!");
        resourceBaseName = name;
    }

    protected String getResourceBaseName() {
        return resourceBaseName;
    }

    protected void addElement(String name, String parent, int childPolicy) {
        part(parent);
        if(childPolicy < CHILD_POLICY_EMPTY || childPolicy > CHILD_POLICY_MAX || childPolicy == CHILD_POLICY_REPEAT)
            throw new IllegalArgumentException("Invalid value for childPolicy!");
        make(name, parent, childPolicy, 0, 0);
    }

    protected void addElement(String name, String parent, int minChildren, int maxChildren) {
        part(parent);
        checkRange(minChildren, maxChildren);
        make(name, parent, CHILD_POLICY_REPEAT, minChildren, maxChildren);
    }

    /** An element can have several parents */
    protected void addChildElement(String name, String parent) {
        Part above = part(parent), p = part(name);
        above.children.add(name);
        p.parents.add(parent);
    }

    protected void removeElement(String name) {
        Part p = (Part)elements.get(name);
        if(p == null) return;
        for(int i = 0; i < p.parents.size(); i++) part((String)p.parents.get(i)).children.remove(name);
        elements.remove(name);
    }

    private Values add(String element, String name, int type, int dataType, boolean required, String preset) {
        Part p = part(element);
        if(name == null) throw new IllegalArgumentException("attrName == null!");
        if(dataType < DATATYPE_STRING || dataType > DATATYPE_DOUBLE) throw new IllegalArgumentException("Invalid value for dataType!");
        Values v = new Values();
        v.name = name;
        v.type = type;
        v.dataType = dataType;
        v.required = required;
        v.preset = preset;
        for(int i = 0; i < p.attributes.size(); i++)
            if(((Values)p.attributes.get(i)).name.equals(name)) p.attributes.remove(i);
        p.attributes.add(v);
        return v;
    }

    private static List check(List values) {
        if(values == null) throw new IllegalArgumentException("enumeratedValues == null!");
        if(values.isEmpty()) throw new IllegalArgumentException("enumeratedValues is empty!");
        return values;
    }

    protected void addAttribute(String element, String name, int dataType, boolean required, String preset) {
        add(element, name, VALUE_ARBITRARY, dataType, required, preset);
    }

    protected void addAttribute(String element, String name, int dataType, boolean required, String preset, List values) {
        check(values);
        for(int i = 0; i < values.size(); i++)
            if(!(values.get(i) instanceof String)) throw new IllegalArgumentException("enumeratedValues contains a non-String value!");
        add(element, name, VALUE_ENUMERATION, dataType, required, preset).all = values;
    }

    protected void addAttribute(String element, String name, int dataType, boolean required, String preset,
                                String min, String max, boolean minInclusive, boolean maxInclusive) {
        Values v = add(element, name, VALUE_RANGE | (minInclusive ? VALUE_RANGE_MIN_INCLUSIVE_MASK : 0) |
                       (maxInclusive ? VALUE_RANGE_MAX_INCLUSIVE_MASK : 0), dataType, required, preset);
        v.min = min;
        v.max = max;
    }

    protected void addAttribute(String element, String name, int dataType, boolean required, int listMin, int listMax) {
        if(listMin < 0 || listMin > listMax) throw new IllegalArgumentException("Invalid list bounds!");
        Values v = add(element, name, VALUE_LIST, dataType, required, null);
        v.listMin = listMin;
        v.listMax = listMax;
    }

    protected void addBooleanAttribute(String element, String name, boolean hasPreset, boolean preset) {
        ArrayList values = new ArrayList();
        values.add("TRUE");
        values.add("FALSE");
        addAttribute(element, name, DATATYPE_BOOLEAN, true, hasPreset ? preset ? "TRUE" : "FALSE" : null, values);
    }

    protected void removeAttribute(String element, String name) {
        Part p = part(element);
        for(int i = 0; i < p.attributes.size(); i++)
            if(((Values)p.attributes.get(i)).name.equals(name)) p.attributes.remove(i);
    }

    private Values object(String element, int type, Class c, boolean required, Object preset) {
        Part p = part(element);
        p.object = new Values();
        p.object.type = type;
        p.object.objectClass = c;
        p.object.required = required;
        p.object.preset = preset;
        return p.object;
    }

    protected void addObjectValue(String element, Class c, boolean required, Object preset) {
        object(element, VALUE_ARBITRARY, c, required, preset);
    }

    protected void addObjectValue(String element, Class c, boolean required, Object preset, List values) {
        check(values);
        for(int i = 0; i < values.size(); i++)
            if(!c.isInstance(values.get(i))) throw new IllegalArgumentException("enumeratedValues contains a value not of class classType!");
        object(element, VALUE_ENUMERATION, c, required, preset).all = values;
    }

    protected void addObjectValue(String element, Class c, Object preset, Comparable min, Comparable max,
                                  boolean minInclusive, boolean maxInclusive) {
        Values v = object(element, VALUE_RANGE | (minInclusive ? VALUE_RANGE_MIN_INCLUSIVE_MASK : 0) |
                          (maxInclusive ? VALUE_RANGE_MAX_INCLUSIVE_MASK : 0), c, false, preset);
        v.min = min;
        v.max = max;
    }

    protected void addObjectValue(String element, Class c, int arrayMin, int arrayMax) {
        Values v = object(element, VALUE_LIST, c, false, null);
        v.listMin = arrayMin;
        v.listMax = arrayMax;
    }

    protected void removeObjectValue(String element) {
        part(element).object = null;
    }

    /* ----- IIOMetadataFormat ----- */

    public String getRootName() {
        return rootName;
    }

    public abstract boolean canNodeAppear(String elementName, ImageTypeSpecifier imageType);

    private Part repeated(String element) {
        Part p = part(element);
        if(p.policy != CHILD_POLICY_REPEAT) throw new IllegalArgumentException("Child policy not CHILD_POLICY_REPEAT!");
        return p;
    }

    public int getElementMinChildren(String element) {
        return repeated(element).min;
    }

    public int getElementMaxChildren(String element) {
        return repeated(element).max;
    }

    /** From the resources, null when there are none */
    private String describe(String key, Locale locale) {
        if(locale == null) locale = Locale.getDefault();
        try {
            return ResourceBundle.getBundle(resourceBaseName, locale, getClass().getClassLoader()).getString(key);
        }
        catch(MissingResourceException e) {
            return null;
        }
        catch(NullPointerException e) {
            return null;            // a class of the system has no loader
        }
    }

    public String getElementDescription(String element, Locale locale) {
        part(element);
        return describe(element, locale);
    }

    public int getChildPolicy(String element) {
        return part(element).policy;
    }

    public String[] getChildNames(String element) {
        Part p = part(element);
        return p.policy == CHILD_POLICY_EMPTY ? null : (String[])p.children.toArray(new String[p.children.size()]);
    }

    public String[] getAttributeNames(String element) {
        ArrayList list = part(element).attributes;
        String[] names = new String[list.size()];
        for(int i = 0; i < names.length; i++) names[i] = ((Values)list.get(i)).name;
        return names;
    }

    public int getAttributeValueType(String element, String name) {
        return attribute(element, name).type;
    }

    public int getAttributeDataType(String element, String name) {
        return attribute(element, name).dataType;
    }

    public boolean isAttributeRequired(String element, String name) {
        return attribute(element, name).required;
    }

    public String getAttributeDefaultValue(String element, String name) {
        return (String)attribute(element, name).preset;
    }

    private static Values check(Values v, int type) {
        if((v.type & ~VALUE_RANGE_MIN_MAX_INCLUSIVE_MASK) != type && v.type != type)
            throw new IllegalArgumentException(type == VALUE_ENUMERATION ? "Attribute not an enumeration!" :
                                               type == VALUE_RANGE ? "Attribute not a range!" : "Attribute not a list!");
        return v;
    }

    private static final int VALUE_RANGE_MIN_MAX_INCLUSIVE_MASK = VALUE_RANGE_MIN_INCLUSIVE_MASK | VALUE_RANGE_MAX_INCLUSIVE_MASK;

    public String[] getAttributeEnumerations(String element, String name) {
        List all = check(attribute(element, name), VALUE_ENUMERATION).all;
        return (String[])all.toArray(new String[all.size()]);
    }

    public String getAttributeMinValue(String element, String name) {
        return (String)check(attribute(element, name), VALUE_RANGE).min;
    }

    public String getAttributeMaxValue(String element, String name) {
        return (String)check(attribute(element, name), VALUE_RANGE).max;
    }

    public int getAttributeListMinLength(String element, String name) {
        return check(attribute(element, name), VALUE_LIST).listMin;
    }

    public int getAttributeListMaxLength(String element, String name) {
        return check(attribute(element, name), VALUE_LIST).listMax;
    }

    public String getAttributeDescription(String element, String name, Locale locale) {
        attribute(element, name);
        return describe(element + "/" + name, locale);
    }

    public int getObjectValueType(String element) {
        Values v = part(element).object;
        return v == null ? VALUE_NONE : v.type;
    }

    public Class getObjectClass(String element) {
        return object(element).objectClass;
    }

    public Object getObjectDefaultValue(String element) {
        return object(element).preset;
    }

    public Object[] getObjectEnumerations(String element) {
        Values v = check(object(element), VALUE_ENUMERATION);
        return v.all.toArray((Object[])java.lang.reflect.Array.newInstance(v.objectClass, v.all.size()));
    }

    public Comparable getObjectMinValue(String element) {
        return check(object(element), VALUE_RANGE).min;
    }

    public Comparable getObjectMaxValue(String element) {
        return check(object(element), VALUE_RANGE).max;
    }

    public int getObjectArrayMinLength(String element) {
        return check(object(element), VALUE_LIST).listMin;
    }

    public int getObjectArrayMaxLength(String element) {
        return check(object(element), VALUE_LIST).listMax;
    }

    /** The format "javax_imageio_1.0" */
    public static synchronized IIOMetadataFormat getStandardFormatInstance() {
        if(standard == null) standard = new StandardFormat();
        return standard;
    }
}
