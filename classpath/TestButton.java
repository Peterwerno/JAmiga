public class TestButton {
	public static void main(String[] args) {
		java.awt.Frame myFrame = new java.awt.Frame("Button Test");
		myFrame.setLayout(new java.awt.FlowLayout());
		myFrame.setSize(200, 200);
		System.out.println("Now creating a button:");
		sleeping();
		java.awt.Button myBut = new java.awt.Button("Go");
		java.awt.Button myBut2= new java.awt.Button("Stop");
		System.out.println("Button created!");
		sleeping();
		myFrame.add(myBut);
		myFrame.add(myBut2);
		myFrame.show();
		try {
			Thread.sleep(20000L);
		}
		catch(Exception e) {}
		myFrame.dispose();
		System.exit(1);
	}

	public static void sleeping() {
		try {
			Thread.sleep(2000L);
		}
		catch(Exception e) {}
	}
}

