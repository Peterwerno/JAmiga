import java.util.Calendar;

class TestCalendar {
	public static void main(String[] args) {
		Calendar cal = Calendar.getInstance();
		cal.setTimeInMillis(System.currentTimeMillis());
		System.out.println("hour: " + cal.get(Calendar.HOUR_OF_DAY));
		System.out.println("min: " + cal.get(Calendar.MINUTE));

		String min = "0" + cal.get(Calendar.MINUTE);
		String help = min.substring(min.length() - 1);

		System.out.println("min-String: " + min);
		System.out.println("length: " + min.length());
		System.out.println("chop: " + min.substring(min.length()-2));
		System.out.println("chop: " + min.substring(min.length()-1));
		System.out.println("Lenght: " + help.length());
	}
}