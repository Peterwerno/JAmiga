/*
 * AreaException.java
 *
 * Created on 20. April 2005, 21:18
 */

package org.jamiga.intuition;

/**
 * This Exception is used by area operations in a rastport. It is used to
 * distinguish general intuition exceptions from "Area Exceptions". Probably a
 * little going overboard, but what the heck :)
 *
 * @author  Peter Werno
 */
public class AreaException extends IntuitionException {
    
    /** Creates a new instance of AreaException */
    public AreaException() {
    }
    
    /** Creates a new instance of AreaException with a message */
    public AreaException(String msg) {
        super(msg);
    }
}
