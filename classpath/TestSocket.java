import java.io.InputStream;
import java.io.OutputStream;
import java.net.Socket;

class TestSocket {
	public static void main(String[] args) throws Exception {
		if(args.length > 0) {
			int port = 80;
			try {
				port = new Integer(args[1]).intValue();
			}
			catch(Exception e) {}
			Socket mySock = new Socket(args[0], port);
			
			OutputStream os = mySock.getOutputStream();
			InputStream is  = mySock.getInputStream();
			String request = "GET / HTTP/1.0\n\n";
			if(args.length > 2) request = args[2];
			os.write(request.getBytes());
//			for(int i=0; i<100; i++) System.out.print((char)is.read());
			int rdVal;
			while((rdVal = is.read()) != -1) {
				System.out.print((char)rdVal);
			}
			System.out.println();
			System.out.println("COMPLETED !!!");
			mySock.close();
			System.out.println("Closed");
		}
		else
			System.out.println("Please supply a URL as parameter. You *can* also supply a port as second parameter. Otherwise default is 80. Also, you can define a 'request string' as third parameter. Otherwise, default is 'GET / HTTP/1.0'");
	}
}