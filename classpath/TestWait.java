class TestWait extends Thread {
	public void run() {
		try {
			System.out.println("Now Waiting ...");
			synchronized(this) {
				this.wait();
				System.out.println("Continuing!");
			}
		}
		catch(Exception e) {
			System.out.println("Error " + e.toString());
		}
	}
	
	public static void main(String[] args) throws Exception {
		TestWait myTW = new TestWait();
		myTW.start();
		sleep(5000);
		System.out.println("Notifying...");
		synchronized(myTW) {
			myTW.notify();
			System.out.println("Keeping lock for another 5 seconds ...");
			sleep(5000);
		}
		System.out.println("Lock released!");
	}
}