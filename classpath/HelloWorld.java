class HelloWorld {
	public static String readLine() throws Exception {
		StringBuffer retVal = new StringBuffer("");
		int max = 20;
		int read = System.in.read();

		while((read >= 0) && (read != 13) && (read != 10) && (--max > 0)) {
			retVal.append((char)read);
			read = System.in.read();
		}
		return retVal.toString();
	}

	public static void main(String[] args) throws Exception {
		System.out.println("Please enter your name:");
		String myStr = readLine();
		System.out.println("Hallo " + myStr);
	}
}

