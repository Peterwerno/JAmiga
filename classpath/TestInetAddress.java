import java.net.InetAddress;

class TestInetAddress {
	public static void main(String[] args) throws Exception {
		System.out.println("Localhost name: " + InetAddress.getLocalHost().getHostName());
		System.out.println("Localhost addr: " + InetAddress.getLocalHost().getHostAddress());

		if(args.length > 0) {
			InetAddress anAddress = InetAddress.getByName(args[0]);
			System.out.println(args[0] + " name: " + anAddress.getHostName());
			System.out.println(args[0] + " addr: " + anAddress.getHostAddress());
		}
		else
			System.out.println("For checking a certain address, please provide address as parameter");
	}
}