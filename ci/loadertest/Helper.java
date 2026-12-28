package plug;

/** See Main */
public class Helper implements Named {
    final int number;
    int total;

    Helper(int n) { number = n; }

    public String name() { return "helper " + number; }

    int add(int i) { total += i; return number; }

    static int twice(int i) { return i * 2; }

    void fail() throws Failure { throw new Failure("on purpose"); }
}
