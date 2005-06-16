/*
 * Tag.java
 *
 * Created on 27. Februar 2005, 17:52
 */

package org.jamiga.intuition;

/**
 * This class represents a Tag. Tag store additional information about objects,
 * e.g. Windows, Gadgets, etc.
 *
 * @author  peter
 */
public class Tag {
    /** Definitions of available tag names */
    
    
    /** Definitions of available tag types */
    public static final int TAG_TYPE_INT    = 1;
    public static final int TAG_TYPE_STRING = 2;
    
    /** Stores the tag type */
    int type;
    /** Stores the tag "Name" */
    int name;
    /** Stores the integer content */
    int intValue;
    /** Stores the String content */
    String stringValue;
    
    /**
     * Creates a new instance of Tag
     * The created tag will be an INT Type Tag
     *
     * @param name (int) the tag "name" (see defines above)
     * @param value (int) the tag value
     */
    public Tag(int name, int value) {
        type = TAG_TYPE_INT;
        this.name = name;
        this.intValue = value;
    }
    
    /**
     * Creates a new instance of Tag
     * The created tag will be a String Type Tag
     *
     * @param name (int) the tag "name" (see defines above)
     * @param value (String) the tag value
     */
    public Tag(int name, String value) {
        type = TAG_TYPE_STRING;
        this.name = name;
        this.stringValue = value;
    }
    
}
