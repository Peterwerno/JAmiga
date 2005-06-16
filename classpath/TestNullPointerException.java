/*
 * TestNullPointerException.java
 *
 * Created on 2. Mai 2005, 21:10
 */

/**
 * This class causes a null pointer exception and should also catch it appropriately
 * @author  peter
 */
public class TestNullPointerException {
    
    /** Creates a new instance of TestNullPointerException */
    public TestNullPointerException() {
    }
    
    /**
     * @param args the command line arguments
     */
    public static void main(String[] args) {
        Object myObj = null;
        try {
            System.out.println("Now running .toString on a null object");
            System.out.println("Result: " + myObj.toString());
        }
        catch (NullPointerException npe) {
            System.out.println("Caused a NullPointerException !!");
        }
    }
}
