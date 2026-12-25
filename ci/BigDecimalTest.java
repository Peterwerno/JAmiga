import java.math.BigDecimal;

/**
 * Prints results of java.math.BigDecimal; must print the same as with the JDK
 * (numbers whose text the JDK writes with an exponent since Java 5 are left out).
 *
 * Usage: java -cp test/ BigDecimalTest
 */
public class BigDecimalTest {
    static final String[] V = { "0", "0.00", "1", "-1", "3", "100", "0.5", "0.05", "0.25", "-0.05",
        "2.5", "-2.5", "1234.5678", "99999999999999999999.99", "1.5e-3", ".5", "+7", "0.30", "", "1e", "1e+", "abc", "-", "1.2.3" };

    static BigDecimal parse(String s) {
        try {
            return new BigDecimal(s);
        }
        catch(NumberFormatException e) {
            System.out.println("'" + s + "' NumberFormatException");
            return null;
        }
    }

    static String divide(BigDecimal a, BigDecimal b, int scale, int rounding) {
        try {
            return a.divide(b, scale, rounding).toString();
        }
        catch(ArithmeticException e) {
            return "ArithmeticException";
        }
    }

    public static void main(String[] args) {
        for(int i = 0; i < V.length; i++) {
            BigDecimal a = parse(V[i]);
            if(a == null) continue;
            System.out.println(a + " scale " + a.scale() + " " + a.negate() + " " + a.abs() + " " + a.signum()
                + " " + a.toBigInteger() + " " + a.doubleValue());
            for(int k = 0; k < V.length - 6; k++) {
                BigDecimal b = new BigDecimal(V[k]);
                System.out.println(a + " " + b + ": " + a.add(b) + " " + a.subtract(b) + " " + a.multiply(b)
                    + " " + a.compareTo(b) + " " + a.equals(b) + " " + a.max(b) + " " + a.min(b)
                    + " " + divide(a, b, 6, BigDecimal.ROUND_HALF_UP));
            }
            StringBuffer s = new StringBuffer("rounded");
            for(int r = BigDecimal.ROUND_UP; r <= BigDecimal.ROUND_UNNECESSARY; r++)
                s.append(' ').append(divide(a, new BigDecimal("1"), 1, r));
            System.out.println(s);
        }
        double[] d = { 0, 1, 0.5, 0.1, -2.75, 1e10, 123456.789 };
        for(int i = 0; i < d.length; i++)
            System.out.println(new BigDecimal(d[i]));
    }
}
