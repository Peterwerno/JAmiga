import java.awt.*;

class TestFrame {
	public static void main(String[] args) throws Exception {
		Frame myFrame = new Frame("Hallo Welt");
		myFrame.setSize(200, 200);
		myFrame.show();
		Thread.sleep(5000);
                myFrame.setSize(400, 400);
                Thread.sleep(5000);
//		myFrame.hide();
		myFrame.dispose();
		System.exit(1);
	}
}