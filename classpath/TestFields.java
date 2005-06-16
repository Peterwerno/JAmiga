/*
 * TestFields.java
 *
 * Created on 12. MŠrz 2005, 21:15
 */

import java.lang.reflect.Field;
import java.awt.event.KeyEvent;

/**
 *
 * @author  peter
 */
public class TestFields {
    
    /** Creates a new instance of TestFields */
    public TestFields() {
    }
    
    /**
     * @param args the command line arguments
     */
    public static void main(String[] args) {
        System.out.println("Obtaining all fields in System");
        Field[] fields = KeyEvent.class.getFields();
        System.out.println("Returned!!");
        for(int i=0; i<fields.length; i++) {
            System.out.println("Field: " + i + " = " + fields[i].getName());
        }
    }
    
}
