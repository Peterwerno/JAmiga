/*
 * TestThreads2.java
 *
 * Created on 12. MŠrz 2005, 21:28
 */

/**
 *
 * @author  peter
 */
public class TestThreads2 {
    
    /** Creates a new instance of TestThreads2 */
    public TestThreads2() {
    }
    
    /**
     * @param args the command line arguments
     */
    public static void main(String[] args) {
        Thread myThread = Thread.currentThread();
        System.out.println("Current Thread is: " + myThread.toString());
        System.out.println("name: " + myThread.getName());
        ThreadGroup myGroup = myThread.getThreadGroup();
        if(myGroup == null)
            System.out.println("ThreadGroup is null!!");
        else {
            System.out.println("ThreadGroup is: " + myGroup.toString());
            System.out.println("group name: " + myGroup.getName());
        }
    }
    
}
