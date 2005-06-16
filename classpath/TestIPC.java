/*
 * TestIPC.java
 *
 * Created on 11. MŠrz 2005, 21:50
 */

/**
 *
 * @author  peter
 */
public class TestIPC extends Thread {
    public static Object lockObject = new Object();
    /** Creates a new instance of TestIPC */
    public TestIPC() {
    }
    
    public void run() {
        System.out.println("SubThread started, now waiting for 4 seconds");
        try { Thread.sleep(4000); } catch (Exception e) {}
        
        synchronized (lockObject) {
            System.out.println("Have the lock now! Sending notify");
            try {
                lockObject.notify();
            }
            catch (Exception e) {}
            System.out.println("Done, ending subthread");
        }
    }
    
    /**
     * @param args the command line arguments
     */
    public static void main(String[] args) throws Exception {
        synchronized(lockObject) {
            System.out.println("Starting new Thread");
            TestIPC myThread = new TestIPC();
            myThread.start();
            System.out.println("Now waiting on the lock");
            lockObject.wait();
            System.out.println("Signal arrived");
            System.out.println("Now starting the thread again!");
            myThread = new TestIPC();
            myThread.start();
            System.out.println("Now waiting a second time");
            lockObject.wait();
            System.out.println("Signal arrived again");
        }
    }
    
}
