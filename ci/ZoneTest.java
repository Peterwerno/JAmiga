/* Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL). */

import java.text.SimpleDateFormat;
import java.util.*;

/**
 * Time zones with their history. The output must be that of a JDK 8 with the
 * same tz database (ci/TimeZones.java). "all first step": checksums of all
 * zones; "short" or nothing: names, dates and calendars of some.
 */
public class ZoneTest {
    static final long YEAR = 31556952000L;

    static void all(int first, int step) {
        String[] ids = TimeZone.getAvailableIDs();
        Arrays.sort(ids);
        System.out.println(ids.length);
        Date d = new Date(0);
        for (int k = first; k < ids.length; k += step) {
            TimeZone z = TimeZone.getTimeZone(ids[k]);
            int sum = 0, summer = 0;
            // (every 53 days; every 30 days and 7 hours in the time of the rules)
            for (long t = -71 * YEAR; t < 38 * YEAR; t += 53 * 86400000L) sum = sum * 31 + z.getOffset(t);
            for (long t = 38 * YEAR; t < 66 * YEAR; t += 30 * 86400000L + 7 * 3600000) {
                sum = sum * 31 + z.getOffset(t);
                d.setTime(t);
                if (z.inDaylightTime(d)) summer++;
            }
            System.out.println(ids[k] + " " + z.getRawOffset() + " " + z.useDaylightTime() + " " + z.getDSTSavings() + " "
                + sum + " " + summer + " " + z.getDisplayName(false, TimeZone.SHORT, Locale.ENGLISH)
                + " " + z.getDisplayName(true, TimeZone.SHORT, Locale.ENGLISH));
        }
    }

    static void dates(String id) {
        TimeZone z = TimeZone.getTimeZone(id);
        SimpleDateFormat f = new SimpleDateFormat("yyyy-MM-dd HH:mm:ss z Z", Locale.US);
        f.setTimeZone(z);
        System.out.println("--- " + z.getID() + " " + z.getRawOffset());
        long[] times = { -3000000000000L, -2000000000000L, -1300000000000L, -800000000000L, -764000000000L, 0, 200000000000L, 300000000000L,
            323830799000L, 323830800000L, 700000000000L, 1000000000000L, 1174000000000L, 1700000000000L, 1720000000000L, 1800000000000L, 3000000000000L };
        for (int i = 0; i < times.length; i++) System.out.println(f.format(new Date(times[i])));
        // From the fields to the time, also in the hours that there are twice or never
        int[][] fields = { { 1890, 0, 1, 0, 0 }, { 1916, 3, 30, 23, 30 }, { 1945, 6, 1, 12, 0 }, { 1979, 6, 1, 12, 0 }, { 1980, 3, 6, 2, 30 },
            { 1980, 8, 28, 2, 30 }, { 1995, 8, 24, 2, 30 }, { 2006, 2, 26, 1, 59 }, { 2006, 6, 1, 0, 0 }, { 2026, 0, 1, 0, 0 },
            { 2026, 2, 29, 2, 30 }, { 2026, 6, 1, 0, 0 }, { 2026, 9, 25, 3, 0 }, { 2050, 6, 1, 0, 0 }, { 2026, 9, 25, 2, 30 }, { 2026, 10, 1, 1, 30 } };
        Calendar c = new GregorianCalendar(z);
        for (int i = 0; i < fields.length; i++) {
            c.clear();
            c.set(fields[i][0], fields[i][1], fields[i][2], fields[i][3], fields[i][4]);
            System.out.println(c.getTime().getTime() + " " + c.get(Calendar.ZONE_OFFSET) + " " + c.get(Calendar.DST_OFFSET)
                + " " + c.get(Calendar.HOUR_OF_DAY) + ":" + c.get(Calendar.MINUTE)
                + " " + z.getOffset(GregorianCalendar.AD, fields[i][0], fields[i][1], fields[i][2], c.get(Calendar.DAY_OF_WEEK), 43200000));
        }
        c.setTime(new Date(1000000000000L));
        c.set(Calendar.YEAR, 1900);
        System.out.println(c.getTime().getTime());
        c.set(Calendar.YEAR, 2030);
        System.out.println(c.getTime().getTime());
        c.add(Calendar.YEAR, -60);
        System.out.println(c.getTime().getTime());
    }

    /** Own rules of all kinds: the hours around each change */
    static void rules() {
        int[][] r = { { 2, -1, 1, 7200000, 0, 9, -1, 1, 10800000, 0 }, { 3, 1, 1, 7200000, 1, 9, -1, 1, 7200000, 1 },
            { 2, 8, -1, 3600000, 2, 10, 1, -1, 3600000, 2 }, { 9, 25, -7, 0, 0, 2, 22, -6, 0, 0 }, { 5, 15, 0, 43200000, 0, 7, -20, -3, 82800000, 0 },
            { 1, 22, -1, 7200000, 0, 11, 2, 7, 1800000, 1 } };
        for (int i = 0; i < r.length; i++) {
            int[] a = r[i];
            SimpleTimeZone z = new SimpleTimeZone(i * 1800000 - 3600000, "X" + i, a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7], a[8], a[9], i == 3 ? 1800000 : 3600000);
            if (i == 2) z.setStartYear(1999);
            int last = 0, sum = 0;
            for (long t = 28 * YEAR; t < 33 * YEAR; t += 1800000) {
                int o = z.getOffset(t);
                if (o != last) System.out.print(t + ":" + o + " ");
                last = o;
            }
            Calendar c = new GregorianCalendar(z);
            for (int k = 0; k < 800; k++) {
                c.clear();
                c.set(2000, 0, 1 + k / 2, k % 2 + 1, 30);
                sum = sum * 31 + (int) (c.getTime().getTime() / 1000) + c.get(Calendar.DST_OFFSET);
            }
            System.out.println(sum + " " + z.getDSTSavings());
        }
    }

    public static void main(String[] args) throws Exception {
        if (args.length > 1) {
            all(Integer.parseInt(args[1]), Integer.parseInt(args[2]));
            return;
        }
        String[] ids = { "Europe/Berlin", "Asia/Kolkata", "America/New_York", "Europe/London", "Australia/Sydney", "Africa/Casablanca",
            "Europe/Moscow", "PST" };
        for (int i = 0; i < ids.length; i++) dates(ids[i]);
        if (args.length == 0) rules(); // ("short": without them)
        String[] custom = { "GMT+5", "GMT-05:30", "GMT+0530", "GMT+530", "GMT+24", "GMT+5:3", "GMT+", "GMT", "UTC", "gmt", "Nowhere/Land", "GMT+00:00", "GMT5", "GMT+1:60" };
        for (int i = 0; i < custom.length; i++) {
            TimeZone z = TimeZone.getTimeZone(custom[i]);
            System.out.println(custom[i] + ": " + z.getID() + " " + z.getRawOffset() + " " + z.getDisplayName(Locale.ENGLISH));
        }
        String[] some = TimeZone.getAvailableIDs(19800000);
        Arrays.sort(some);
        System.out.println(Arrays.asList(some));
        System.out.println(TimeZone.getTimeZone("Asia/Kolkata").getDisplayName(Locale.ENGLISH) + ", "
            + TimeZone.getTimeZone("Asia/Tokyo").getDisplayName(false, TimeZone.SHORT, Locale.ENGLISH));
        TimeZone z = TimeZone.getTimeZone("Europe/Berlin");
        System.out.println(z.equals(TimeZone.getTimeZone("Europe/Berlin")) + " " + z.hasSameRules(TimeZone.getTimeZone("Europe/Paris")));
        z.setRawOffset(0);
        System.out.println(TimeZone.getTimeZone("Europe/Berlin").getRawOffset());
        java.io.ByteArrayOutputStream b = new java.io.ByteArrayOutputStream();
        java.io.ObjectOutputStream out = new java.io.ObjectOutputStream(b);
        out.writeObject(TimeZone.getTimeZone("Europe/Berlin"));
        out.close();
        z = (TimeZone) new java.io.ObjectInputStream(new java.io.ByteArrayInputStream(b.toByteArray())).readObject();
        System.out.println(z.getID() + " " + z.getOffset(1720000000000L));
    }
}
