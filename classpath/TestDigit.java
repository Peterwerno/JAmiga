import gnu.java.lang.CharData;

class TestDigit {
	public static void main(String[] args) {
/*		System.out.println("Lenght: " + CharData.UPPER.length());
		for(int i=0; i<100; i++) {
			System.out.println("i: " + i + ", val: " + (int)CharData.UPPER.charAt(i));
		}*/
		if(args.length > 0) {
			for(int i=0; i<args[0].length(); i++) {
				System.out.println("position: " + i + ", char: " + args[0].charAt(i)); // + "readChar: " + Character.readChar(args[0].charAt(i));  

// ", digit: " + Character.digit(args[0].charAt(i), 10));
			}
		}
		else {
			System.out.println("First argument a number please");
			System.out.println("Uppercase c = " + Character.toUpperCase('c'));
		}
	}
}