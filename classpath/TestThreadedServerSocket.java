import java.net.*;
import java.io.*;

class TestThreadedServerSocket extends Thread {
	Socket answerSocket;
	String answer;

	public TestThreadedServerSocket(Socket answerSocket, int visitorNum) {
		this.answerSocket = answerSocket;
		this.answer = "Hello visitor " + visitorNum + "\n";
	}

	public void run() {
		try {
			OutputStream os = answerSocket.getOutputStream();
			byte[] content = answer.getBytes();
			for(int i=0; i<content.length; i++) {
				os.write(content[i]);
				sleep(500);
			}
			os.close();
			answerSocket.close();
		}
		catch(Exception e) {}
	}

	public static void main(String[] args) {
		try {
			int port = new Integer(args[0]).intValue();
			int conns = new Integer(args[1]).intValue();
			int connCount = 0;
			ServerSocket mySS = new ServerSocket(port);
			while(connCount < conns) {
				Socket mySock = mySS.accept();
				TestThreadedServerSocket myTTSS = new TestThreadedServerSocket(mySock, connCount++);
				myTTSS.start();
			}
		}
		catch(Exception e) {
			System.out.println("Please supply two parameters:");
			System.out.println("   TestThreadedServerSocket <port> <connections>");
			System.out.println("      where <port> is the listening port and <connections> the number of connections");
			System.out.println("      that have to arrive before the application quits");
		}
	}
}
