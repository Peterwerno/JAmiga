import java.util.Enumeration;
import java.net.NetworkInterface;

class TestNetworkInterface {
	public static void main(String[] args) throws Exception {
		Enumeration en = NetworkInterface.getNetworkInterfaces();
		if(en != null) {
			while(en.hasMoreElements()) {
				NetworkInterface ni = (NetworkInterface)en.nextElement();
				System.out.println("Name: " + ni.getName());
			}
		}
	}
}