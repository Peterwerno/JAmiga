class TestHighChars {
	public static String test = "\ufffe\uffe0\u1234";
	public static void main(String[] args) {
		for(int i=0; i<test.length(); i++) {
			System.out.println("i: " + i +", val: " + (int)test.charAt(i));
		}
	}
}