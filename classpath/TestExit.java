class TestExit {
	public static void main(String[] args) {
		System.out.println("Now running exit(1)");
		System.exit(1);
		System.out.println("Have run exit(1)... you shouldn't read this line :(");
	}
}