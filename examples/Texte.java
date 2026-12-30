/*
 * The texts of the example programs in the language of the user. Each program
 * has a ResourceBundle, "texte/Bilder" for example, which ci/texte.py makes
 * from examples/texte/LANGUAGE.properties: English for all languages without
 * a file.
 *
 *   static final Texte T = new Texte("Bilder");
 *   status.setText(T.get("loading", name));      // "loading=Loading {0} ..."
 *
 * Try another language: java -Duser.language=fr Bilder, or for all programs
 * SetEnv Language "français".
 */
import java.io.IOException;
import java.io.InputStream;
import java.util.Locale;
import java.util.MissingResourceException;
import java.util.PropertyResourceBundle;
import java.util.ResourceBundle;
import java.util.StringTokenizer;

public class Texte {
    private ResourceBundle bundle;

    /**
     * ResourceBundle.getBundle("texte/" + program) does the same, but looks for
     * up to ten classes and files first.
     */
    public Texte(String program) {
        String language = Locale.getDefault().getLanguage();
        // Bokmål and Nynorsk
        if (language.equals("nb") || language.equals("nn")) language = "no";
        try {
            InputStream in = Texte.class.getResourceAsStream("texte/" + program + "_" + language + ".properties");
            if (in == null) in = Texte.class.getResourceAsStream("texte/" + program + ".properties");
            bundle = new PropertyResourceBundle(in);
            in.close();
        }
        catch (IOException e) {
            throw new RuntimeException(e.toString());
        }
    }

    public String get(String key) {
        try {
            return bundle.getString(key);
        }
        catch (MissingResourceException e) {
            return key;
        }
    }

    /** Puts the values in the places of {0}, {1} and so on */
    public String get(String key, Object[] values) {
        String s = get(key);
        StringBuffer b = new StringBuffer();
        int from = 0, i;
        while ((i = s.indexOf('{', from)) >= 0 && i + 2 < s.length()) {
            int n = s.charAt(i + 1) - '0';
            if (n >= 0 && n < values.length && s.charAt(i + 2) == '}') {
                b.append(s.substring(from, i)).append(values[n]);
                from = i + 3;
            }
            else {
                b.append(s.substring(from, i + 1));
                from = i + 1;
            }
        }
        return b.append(s.substring(from)).toString();
    }

    public String get(String key, Object a) {
        return get(key, new Object[] { a });
    }

    public String get(String key, Object a, Object b) {
        return get(key, new Object[] { a, b });
    }

    public String get(String key, Object a, Object b, Object c) {
        return get(key, new Object[] { a, b, c });
    }

    /** "Small|Medium|Large" */
    public String[] list(String key) {
        StringTokenizer t = new StringTokenizer(get(key), "|");
        String[] list = new String[t.countTokens()];
        for (int i = 0; i < list.length; i++) list[i] = t.nextToken();
        return list;
    }
}
