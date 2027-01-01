/*
 * Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
 */
package java.lang;

import java.io.File;
import java.io.FileDescriptor;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.lang.ProcessBuilder.Redirect;
import java.util.Map;

/**
 * Starts commands of AmigaDOS for ProcessBuilder and Runtime.exec(), instead
 * of the one of OpenJDK for Unix. The natives are those of the version with
 * Java 1.4 (src/java_lang_VMProcess.c). A command has one output only, so
 * there is never anything to read from its error stream.
 */
final class ProcessImpl extends Process {
	/** The command waits when so much of its output has not been read */
	private static final int LIMIT = 65536;

	/** The native part, 0 when the command has closed its input and output */
	private int child;
	private boolean ended;
	private int result;

	/** Output that nobody has read yet: length bytes from start (a ring) */
	private byte[] data = new byte[1024];
	private int start;
	private int length;
	private boolean held;
	private boolean outputClosed;

	private InputStream output = new Output();
	private OutputStream input = new Input();

	static Process start(String[] command, Map<String, String> environment, String dir, Redirect[] redirects, boolean redirectErrorStream) throws IOException {
		if(dir != null) {
			if(!new File(dir).isDirectory()) throw new IOException(dir + ": no such directory");
			dir = amigaName(dir);
		}
		String name = find(amigaName(command[0]), dir);
		if(name == null) throw new IOException(command[0] + ": not found");

		StringBuilder line = new StringBuilder();
		quote(line, name);
		for(int i = 1; i < command.length; i++) {
			line.append(' ');
			quote(line, command[i]);
		}
		String[] variables = null;
		if(environment != null) {
			int n = 0;
			variables = new String[environment.size()];
			for(Map.Entry<String, String> e : environment.entrySet()) variables[n++] = e.getKey() + "=" + e.getValue();
		}

		// Files are opened before the command starts, as they may be missing
		InputStream from = null;
		OutputStream to = null;
		if(redirects != null) {
			for(Redirect r : redirects)
				if(r != null && r != Redirect.PIPE && r != Redirect.INHERIT && r.file() == null) throw new IOException("no pipelines");
			if(redirects[1] == Redirect.INHERIT) to = new FileOutputStream(FileDescriptor.out);
			else if(redirects[1] != Redirect.PIPE) to = new FileOutputStream(redirects[1].file(), redirects[1].append());
			if(redirects[0] != Redirect.PIPE && redirects[0] != Redirect.INHERIT) {
				try {
					from = new FileInputStream(redirects[0].file());
				}
				catch(IOException e) {
					if(redirects[1] != Redirect.INHERIT && to != null) to.close();
					throw e;
				}
			}
		}
		ProcessImpl process = new ProcessImpl(line.toString(), variables, dir);
		if(to != null) {
			copy(process.output, to, redirects[1] != Redirect.INHERIT);
			process.output = ProcessBuilder.NullInputStream.INSTANCE;
		}
		if(redirects != null && redirects[0] != Redirect.PIPE) {
			if(from != null) copy(from, process.input, true);
			else process.input.close();	// (the input of this program stays its own)
			process.input = ProcessBuilder.NullOutputStream.INSTANCE;
		}
		return process;
	}

	/** A thread that copies everything */
	private static void copy(InputStream from, OutputStream to, boolean close) {
		Thread thread = new Thread(group(), "Runtime.exec copy") {
			public void run() {
				try(from) {
					from.transferTo(to);
					if(close) to.close();
				}
				catch(IOException e) {
					// (the command or the file has ended)
				}
			}
		};
		thread.setDaemon(true);
		thread.start();
	}

	/** Not the group of the calling thread, which may wait for its end */
	private static ThreadGroup group() {
		ThreadGroup group = Thread.currentThread().getThreadGroup();

		while(group.getParent() != null) group = group.getParent();
		return group;
	}

	/** /Work:dir/x is Work:dir/x for AmigaDOS, and Work:/x is Work:x */
	private static String amigaName(String name) {
		int colon = name.indexOf(':');

		if(colon < 0) return name;
		if(name.startsWith("/")) {
			name = name.substring(1);
			colon--;
		}
		while(name.startsWith("/", colon + 1)) name = name.substring(0, colon + 1) + name.substring(colon + 2);
		return name;
	}

	private static String find(String command, String dir) {
		String name = null;

		// Programs start java and javac as in a JDK, but our commands are not in
		// a drawer "bin" (if there are files, they are only for programs that
		// look for them)
		if(command.endsWith("bin/java") || command.endsWith("bin/javac"))
			name = nativeFind(command.substring(0, command.lastIndexOf("bin/")) + command.substring(command.lastIndexOf('/') + 1), dir);
		return name != null ? name : nativeFind(command, dir);
	}

	/** An argument as the Shell and ReadArgs() want it */
	private static void quote(StringBuilder line, String arg) {
		boolean plain = arg.length() > 0;

		for(int i = 0; plain && i < arg.length(); i++) plain = " \t\n\"*;=<>|`+".indexOf(arg.charAt(i)) < 0;
		if(plain) {
			line.append(arg);
			return;
		}
		line.append('"');
		for(int i = 0; i < arg.length(); i++) {
			char c = arg.charAt(i);
			if(c == '\n') line.append("*N");
			else {
				if(c == '"' || c == '*') line.append('*');
				line.append(c);
			}
		}
		line.append('"');
	}

	private ProcessImpl(String line, String[] environment, String dir) throws IOException {
		int c = nativeOpen();

		if(c == 0) throw new IOException("not enough memory");
		child = c;
		Thread serve = new Thread(group(), "Runtime.exec I/O") {
			public void run() {
				byte[] buffer = new byte[4096];

				while(add(buffer, nativeServe(c, buffer))) ;
			}
		};
		Thread run = new Thread(group(), "Runtime.exec") {
			public void run() {
				end(nativeRun(c, line, dir, environment));
			}
		};
		serve.setDaemon(true);
		run.setDaemon(true);
		serve.start();
		run.start();
	}

	private synchronized void end(int code) {
		result = code;
		ended = true;
		notifyAll();
	}

	/** Output of the command, or (-1) its end */
	private synchronized boolean add(byte[] buffer, int n) {
		if(n < 0) {
			nativeFree(child);
			child = 0;
		}
		else if(!outputClosed) {
			if(length + n > data.length) {
				byte[] more = new byte[Math.max(2 * data.length, length + n)];
				int first = Math.min(length, data.length - start);
				System.arraycopy(data, start, more, 0, first);
				System.arraycopy(data, 0, more, first, length - first);
				data = more;
				start = 0;
			}
			int end = (start + length) % data.length;
			int first = Math.min(n, data.length - end);
			System.arraycopy(buffer, 0, data, end, first);
			System.arraycopy(buffer, first, data, 0, n - first);
			length += n;
			if(length >= LIMIT && !held)
				hold(true);
		}
		notifyAll();
		return n >= 0;
	}

	private void hold(boolean on) {
		held = on;
		if(child != 0)
			nativeHold(child, on);
	}

	private synchronized int read(byte[] buffer, int offset, int count) throws IOException {
		if(offset < 0 || count < 0 || count > buffer.length - offset)
			throw new IndexOutOfBoundsException();
		if(count == 0)
			return 0;
		while(length == 0) {
			if(outputClosed)
				throw new IOException("stream closed");
			if(child == 0)
				return -1;
			try {
				wait();
			}
			catch (InterruptedException e) {
				Thread.currentThread().interrupt();
				throw new java.io.InterruptedIOException();
			}
		}
		int n = Math.min(count, Math.min(length, data.length - start));
		System.arraycopy(data, start, buffer, offset, n);
		start = (start + n) % data.length;
		length -= n;
		if(held && length < LIMIT / 2)
			hold(false);
		return n;
	}

	private synchronized void closeOutput() {
		outputClosed = true;
		length = 0;
		if(held)
			hold(false);
		notifyAll();
	}

	private synchronized void feed(byte[] buffer, int offset, int count) throws IOException {
		if(child == 0) {
			if(count == 0)
				return;
			throw new IOException("the command has ended");
		}
		if(!nativeFeed(child, buffer, offset, count))
			throw new IOException("not enough memory");
	}

	public OutputStream getOutputStream() {
		return input;
	}

	public InputStream getInputStream() {
		return output;
	}

	public InputStream getErrorStream() {
		return ProcessBuilder.NullInputStream.INSTANCE;
	}

	public synchronized int waitFor() throws InterruptedException {
		while(!ended)
			wait();
		return result;
	}

	public synchronized int exitValue() {
		if(!ended)
			throw new IllegalThreadStateException("process has not exited");
		return result;
	}

	/** Sends the command a Ctrl-C; AmigaDOS cannot end it by force */
	public synchronized void destroy() {
		if(ended)
			return;
		closeOutput();
		if(child != 0) {
			nativeFeed(child, null, 0, 0);
			nativeBreak(child);
		}
	}

	private final class Output extends InputStream {
		public int read() throws IOException {
			byte[] b = new byte[1];
			return ProcessImpl.this.read(b, 0, 1) < 0 ? -1 : b[0] & 255;
		}

		public int read(byte[] buffer, int offset, int count) throws IOException {
			return ProcessImpl.this.read(buffer, offset, count);
		}

		public int available() {
			synchronized (ProcessImpl.this) {
				return length;
			}
		}

		public void close() {
			closeOutput();
		}
	}

	private final class Input extends OutputStream {
		private boolean closed;

		public void write(int b) throws IOException {
			write(new byte[] { (byte) b }, 0, 1);
		}

		public void write(byte[] buffer, int offset, int count) throws IOException {
			if(offset < 0 || count < 0 || count > buffer.length - offset)
				throw new IndexOutOfBoundsException();
			if(closed)
				throw new IOException("stream closed");
			if(count > 0)
				feed(buffer, offset, count);
		}

		public void close() throws IOException {
			if(closed)
				return;
			closed = true;
			feed(null, 0, 0);
		}
	}

	private static native int nativeOpen();

	private static native int nativeServe(int child, byte[] buffer);

	private static native void nativeFree(int child);

	private static native boolean nativeFeed(int child, byte[] buffer, int offset, int length);

	private static native void nativeHold(int child, boolean on);

	private static native void nativeBreak(int child);

	private static native int nativeRun(int child, String command, String dir, String[] env);

	private static native String nativeFind(String command, String dir);
}
