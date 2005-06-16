/*
 * Pen.java
 *
 * Created on 25. Februar 2005, 22:46
 */

package org.jamiga.intuition;

/**
 *
 * @author  peter
 */
public class Pen {
    /** Stores the pen number */
    int penNumber;
    
    /**
     * Creates a new instance of Pen. This can only be called natively, after
     * the pen number has already been obtained
     *
     * @param penNumber (int)
     */
    protected Pen(int penNumber) {
        this.penNumber = penNumber;
    }
    
    /**
     * Returns the pen number
     *
     * @return the pen number (int)
     */
    int getPenNumber() {
        return this.penNumber;
    }
}
