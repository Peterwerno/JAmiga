/*
 * JAmigaClassLoader.java
 *
 * Created on 24. Januar 2004, 10:58
 */

package org.jamiga.startup;

/**
 *
 * @author  Peter Werno
 */
public class JAmigaClassLoader extends ClassLoader {
    
    /** Creates a new instance of JAmigaClassLoader */
    public JAmigaClassLoader() {
    }
    
    public JAmigaClassLoader(ClassLoader cl) {
        super(cl);
    }
    
}
