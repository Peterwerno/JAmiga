public class TestThreads extends Thread {
	int num;

	public TestThreads(int num) {
		this.num = num;
	}

	public void run() {
		for(int i=0; i<5; i++) {
			System.out.println("Sub-Thread " + num + " : " + i);
			try { Thread.sleep(500); } catch(Exception e) {}
		}
	}
		
	public static void main(String[] args) {
		System.out.println("Starting another thread");
		
		for(int i=0; i<10; i++) {
			TestThreads myThread = new TestThreads(i);
			myThread.start();
		}
		
		try { Thread.sleep(250); } catch(Exception e) {}
		for(int i=0; i<10; i++) {
			System.out.println("Main Thread: " + i);
			try { Thread.sleep(500); } catch(Exception e) {}
		}
	}
}
