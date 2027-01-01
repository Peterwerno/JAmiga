// Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
// java.lang.management and JMX: Tomcat and NetBeans do not start without
import java.lang.management.*;
import javax.management.*;
import javax.management.openmbean.CompositeData;

public class ManagementTest {
	public interface CounterMBean { int getCount(); void setCount(int count); int add(int a, int b); }

	public static class Counter implements CounterMBean {
		private int count = 3;
		public int getCount() { return count; }
		public void setCount(int count) { this.count = count; }
		public int add(int a, int b) { return a + b; }
	}

	static boolean has(ThreadInfo[] all, String name) {
		for (ThreadInfo info : all) if (info != null && info.getThreadName().equals(name)) return true;
		return false;
	}

	public static void main(String[] args) throws Exception {
		MBeanServer server = ManagementFactory.getPlatformMBeanServer();
		ObjectName name = new ObjectName("de.jamiga:type=Counter");
		server.registerMBean(new Counter(), name);
		server.setAttribute(name, new Attribute("Count", 7));
		System.out.println(server.getAttribute(name, "Count") + " " + server.invoke(name, "add", new Object[] { 2, 3 }, new String[] { "int", "int" }));
		for (MBeanAttributeInfo info : server.getMBeanInfo(name).getAttributes()) System.out.println(info.getName() + " " + info.getType());
		server.unregisterMBean(name);
		System.out.println(server.isRegistered(name));

		CompositeData heap = (CompositeData)server.getAttribute(new ObjectName("java.lang:type=Memory"), "HeapMemoryUsage");
		System.out.println("heap " + ((Long)heap.get("used") > 0) + " " + ((Long)heap.get("used") <= (Long)heap.get("max")));
		System.out.println("not heap " + (ManagementFactory.getMemoryMXBean().getNonHeapMemoryUsage().getUsed() >= 0));

		Thread other = new Thread(() -> { try { Thread.sleep(20000); } catch (InterruptedException e) { } }, "Other");
		other.setDaemon(true);
		other.start();
		ThreadMXBean threads = ManagementFactory.getThreadMXBean();
		System.out.println("threads " + (threads.getThreadCount() >= 2) + " " + (threads.getDaemonThreadCount() >= 1) + " " + (threads.getPeakThreadCount() >= threads.getThreadCount())
			+ " " + (threads.getTotalStartedThreadCount() >= 2));
		ThreadInfo info = threads.getThreadInfo(other.getId());
		System.out.println(info.getThreadName() + " " + (info.getThreadId() == other.getId()) + " " + threads.getThreadInfo(99999));
		System.out.println("all " + has(threads.dumpAllThreads(false, false), "Other") + " " + has(threads.getThreadInfo(threads.getAllThreadIds()), "Other"));
		System.out.println("deadlocks " + threads.findDeadlockedThreads());
		other.interrupt();

		RuntimeMXBean runtime = ManagementFactory.getRuntimeMXBean();
		System.out.println("runtime " + (runtime.getUptime() >= 0) + " " + (runtime.getStartTime() > 0) + " " + runtime.getName().contains("@") + " " + runtime.getSpecVersion());
		System.out.println("system " + (ManagementFactory.getOperatingSystemMXBean().getAvailableProcessors() > 0));
		System.out.println("memory " + (((com.sun.management.OperatingSystemMXBean)ManagementFactory.getOperatingSystemMXBean()).getTotalMemorySize() > 0));
	}
}
