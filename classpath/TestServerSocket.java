import java.io.*;
import java.net.*;

class TestServerSocket {
	public static String message = "Hello visitor!\n";
	public static void main(String[] args) {
		try {
			int port = new Integer(args[0]).intValue();
System.out.println("Now opening server socket");
			ServerSocket mySS = new ServerSocket(port);
System.out.println("Waiting for incoming connections");
			Socket mySock = mySS.accept();
System.out.println("Sending reply");
			OutputStream os = mySock.getOutputStream();
			os.write(message.getBytes());
			os.close();
			mySock.close();
			mySS.close();
		}
		catch(Exception e) {
			System.out.println("Please provide Port Number as first parameter");
		}
	}
}