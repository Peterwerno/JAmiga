class TestPutGetField {
	int myField;

	public void testIt() {
		System.out.println("NOw storing '1' in the field");
		myField = 1;
		System.out.println("Field content: " + myField);
	}
	

	
	public static void main(String[] args) {
		TestPutGetField test = new TestPutGetField();
		test.testIt();
	}
}