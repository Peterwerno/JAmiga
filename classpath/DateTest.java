import java.util.Date;

class DateTest {
	public static void main(String[] args) {
		Date testDate = new Date();
		System.out.println("Day:   " + testDate.getDate());
		System.out.println("Month: " + testDate.getMonth());
		System.out.println("Year:  " + testDate.getYear());
		System.out.println("Hour:  " + testDate.getHours());
		System.out.println("Min:   " + testDate.getMinutes());
		System.out.println("Sec:   " + testDate.getSeconds());
		System.out.println("Current Date/Time is: " + testDate);
	}
}