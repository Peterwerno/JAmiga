import java.util.EventObject;

class TestEventObject {
	public static void main(String[] args) {
		Object source = new Object();
		EventObject eo = new EventObject(source);
		System.out.println("Finished");
	}
}