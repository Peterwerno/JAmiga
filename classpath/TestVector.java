import java.util.Vector;
import java.util.Iterator;

class TestVector {
	public static void main(String[] args) throws Exception {
		System.out.println("Reserving new 'Vector'");
		Vector myVec = new Vector();
		System.out.println("Adding Integer");
		myVec.add(new Integer(25));
		System.out.println("Adding Double");
		myVec.add(new Double(123.456));
		System.out.println("Adding String");
		myVec.add("Hello World");
		
		System.out.println("Now getting iterator");
		Iterator myIt = myVec.iterator();
		System.out.println("Now iterating...");
		while(myIt.hasNext()) {
			System.out.println(myIt.next().toString());
		}
	}
}