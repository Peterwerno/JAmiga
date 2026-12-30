/* Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL). */

import java.io.*;
import java.lang.reflect.Field;
import java.util.*;
import sun.util.calendar.ZoneInfo;
import sun.util.calendar.ZoneInfoFile;

/**
 * Makes the files in classpath/gnu/java/util/zones from the time zones of the
 * JDK 8 that runs it (the tz database, which is in the public domain). Read
 * by classpath/java/util/HistoricTimeZone.java. To be run again when there
 * is a new tz database: javac -XDignore.symbol.file -d x ci/TimeZones.java,
 * java -cp x TimeZones classpath/gnu/java/util/zones
 *
 * index: number of zones, number of names (short); for each zone 20 bytes:
 * standard time in minutes (short), summer time in minutes (byte, 0 if there
 * is none now), its begin and its end (month, day, day of the week, minutes
 * (short), kind of time: as for SimpleTimeZone), the first year in which this
 * is right for all time (short), number of the file with the history (byte),
 * position in it (short); then for each name, sorted: its length and the name,
 * zone (short), number in the file names (short).
 * history files (one for each part of the world): number of offsets (byte), each
 * with standard time and summer time in seconds (int, short); number of
 * changes (short), each with the time since the one before (varint, half hours
 * * 2, or seconds * 2 + 1), and its offset (byte). The first offset is that
 * from before the first change; the time begins in 1900.
 * names: number, then the four names in English for each: standard time and
 * summer time, long and short.
 */
public class TimeZones {
    static final long START = -2208988800L;
    // As in HistoricTimeZone.java
    static final String[] PARTS = { "Other", "Africa", "America", "Antarctica", "Arctic", "Asia",
        "Atlantic", "Australia", "Chile", "Europe", "Indian", "Pacific", "SystemV" };

    static Object field(ZoneInfo z, String name) throws Exception {
        Field f = ZoneInfo.class.getDeclaredField(name);
        f.setAccessible(true);
        return f.get(z);
    }

    static long year(int year) {
        GregorianCalendar c = new GregorianCalendar(TimeZone.getTimeZone("UTC"));
        c.clear();
        c.set(year, 0, 1);
        return c.getTimeInMillis();
    }

    static int yearOf(long time) {
        GregorianCalendar c = new GregorianCalendar(TimeZone.getTimeZone("UTC"));
        c.setTimeInMillis(time);
        return c.get(Calendar.YEAR);
    }

    /** The changes in a year, for a zone */
    static String changes(TimeZone z, int year) {
        StringBuilder b = new StringBuilder();
        int last = z.getOffset(year(year));
        b.append(last);
        for (long t = year(year); t < year(year + 1); t += 900000) {
            int o = z.getOffset(t);
            if (o != last) b.append(" ").append(t).append(":").append(o);
            last = o;
        }
        return b.toString();
    }

    static void varint(DataOutputStream out, long v) throws IOException {
        while (v > 127) {
            out.writeByte((int) (v & 127 | 128));
            v >>= 7;
        }
        out.writeByte((int) v);
    }

    public static void main(String[] args) throws Exception {
        String[] ids = TimeZone.getAvailableIDs();
        Arrays.sort(ids);
        System.out.println("tz database " + ZoneInfoFile.getVersion() + ", " + ids.length + " names");
        List<String> files = Arrays.asList(PARTS);
        Map<String, ByteArrayOutputStream> histories = new LinkedHashMap<>();
        Map<String, String> places = new HashMap<>();
        List<String> zones = new ArrayList<>(), names = new ArrayList<>();
        List<byte[]> records = new ArrayList<>();
        int[] zoneOf = new int[ids.length], nameOf = new int[ids.length];
        for (int k = 0; k < ids.length; k++) {
            String id = ids[k];
            ZoneInfo z = (ZoneInfo) TimeZone.getTimeZone(id);
            long[] transitions = (long[]) field(z, "transitions");
            int[] offsets = (int[]) field(z, "offsets");
            int[] rule = (int[]) field(z, "simpleTimeZoneParams");
            int saving = (Integer) field(z, "dstSavings");
            int raw = z.getRawOffset();
            if (raw % 60000 != 0) throw new Error(id);
            // When does the rule begin to be right?
            SimpleTimeZone simple = z.getLastRuleInstance();
            int from = 2038;
            if (rule != null) {
                while (changes(z, from - 1).equals(changes(simple, from - 1))) from--;
            } else {
                from = transitions == null || transitions.length == 0 ? Short.MIN_VALUE
                    : yearOf((transitions[transitions.length - 1] >> 12)) + 1;
            }
            ByteArrayOutputStream one = new ByteArrayOutputStream();
            DataOutputStream out = new DataOutputStream(one);
            if (from > 1900) {
                List<Integer> kinds = new ArrayList<>();
                int[] o = new int[2];
                z.getOffsets(year(1850), o);
                kinds.add(o[0]);
                kinds.add(o[1]);
                ByteArrayOutputStream b = new ByteArrayOutputStream();
                DataOutputStream steps = new DataOutputStream(b);
                long last = START;
                int count = 0, before = 0;
                for (long t : transitions) {
                    long at = t >> 12;
                    if (at >= year(from) + 2 * 86400000L) break;
                    if (at % 1000 != 0) throw new Error(id);
                    int all = offsets[(int) (t & 15)], dst = (t >>> 4 & 15) == 0 ? 0 : offsets[(int) (t >>> 4 & 15)];
                    int i = 0;
                    while (i < kinds.size() && (kinds.get(i) != all - dst || kinds.get(i + 1) != dst)) i += 2;
                    if (i == kinds.size()) {
                        kinds.add(all - dst);
                        kinds.add(dst);
                    }
                    if (i == before) continue;
                    before = i;
                    long d = at / 1000 - last;
                    last = at / 1000;
                    if (d < 0) throw new Error(id + " " + at);
                    varint(steps, d % 1800 == 0 ? d / 1800 * 2 : d * 2 + 1);
                    steps.writeByte(i / 2);
                    count++;
                }
                out.writeByte(kinds.size() / 2);
                for (int i = 0; i < kinds.size(); i += 2) {
                    out.writeInt(kinds.get(i) / 1000);
                    out.writeShort(kinds.get(i + 1) / 1000);
                }
                out.writeShort(count);
                b.writeTo(out);
            }
            // The same history as another zone?
            String history = new String(one.toByteArray(), "ISO-8859-1");
            String place = "0,0";
            if (from > 1900) {
                place = places.get(history);
                if (place == null) {
                    String file = id.indexOf('/') > 0 ? id.substring(0, id.indexOf('/')) : "Other";
                    if (!files.contains(file)) throw new Error("PARTS: " + file);
                    if (histories.get(file) == null) histories.put(file, new ByteArrayOutputStream());
                    place = files.indexOf(file) + "," + histories.get(file).size();
                    one.writeTo(histories.get(file));
                    places.put(history, place);
                }
            }
            ByteArrayOutputStream r = new ByteArrayOutputStream();
            out = new DataOutputStream(r);
            out.writeShort(raw / 60000);
            if (saving % 60000 != 0) throw new Error(id);
            out.writeByte(rule == null ? 0 : saving / 60000);
            for (int i = 0; i < 2; i++)
                if (rule == null) out.write(new byte[6]);
                else {
                    int n = rule.length / 2, at = i * n;
                    out.writeByte(rule[at]);
                    out.writeByte(rule[at + 1]);
                    out.writeByte(rule[at + 2]);
                    if (rule[at + 3] % 60000 != 0) throw new Error(id);
                    out.writeShort(rule[at + 3] / 60000);
                    out.writeByte(n == 5 ? rule[at + 4] : 0);
                }
            out.writeShort(from);
            out.writeByte(Integer.parseInt(place.substring(0, place.indexOf(','))));
            out.writeShort(Integer.parseInt(place.substring(place.indexOf(',') + 1)));
            String record = new String(r.toByteArray(), "ISO-8859-1");
            if (r.size() != 20) throw new Error("size " + r.size());
            if (!zones.contains(record)) {
                zones.add(record);
                records.add(r.toByteArray());
            }
            zoneOf[k] = zones.indexOf(record);
            String name = "";
            for (int i = 0; i < 4; i++)
                name += z.getDisplayName(i > 1, i % 2 == 0 ? TimeZone.LONG : TimeZone.SHORT, Locale.ENGLISH) + "\n";
            if (!names.contains(name)) names.add(name);
            nameOf[k] = names.indexOf(name);
        }
        File dir = new File(args[0]);
        try (DataOutputStream out = new DataOutputStream(new FileOutputStream(new File(dir, "index")))) {
            out.writeShort(records.size());
            out.writeShort(ids.length);
            for (byte[] r : records) out.write(r);
            for (int k = 0; k < ids.length; k++) {
                out.writeByte(ids[k].length());
                out.writeBytes(ids[k]);
                out.writeShort(zoneOf[k]);
                out.writeShort(nameOf[k]);
            }
        }
        try (DataOutputStream out = new DataOutputStream(new FileOutputStream(new File(dir, "names")))) {
            for (String n : names) out.writeBytes(n);
        }
        for (String f : histories.keySet())
            try (FileOutputStream out = new FileOutputStream(new File(dir, f))) {
                if (histories.get(f).size() > 65535) throw new Error(f);
                histories.get(f).writeTo(out);
            }
        System.out.println(records.size() + " zones, " + names.size() + " names");
    }
}
