class JITTest {
	public int retVal = 25;

	public int jitFunc() {
		return retVal;
	}
	
	public static void main(String[] args) throws Exception {
		JITTest myJT = new JITTest();
		System.out.println("Call to JIT Function returned: " + myJT.jitFunc());
	}
}