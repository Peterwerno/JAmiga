// Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).

import java.io.File;
import java.io.IOException;
import java.nio.file.Files;

/** Starts NetBeans 29, as its own start program does on other systems. */
public class Start {
    /** The drawer of start.jar */
    static File home() {
        String path = System.getProperty("java.class.path");

        if(path.indexOf(':') > 0 && path.charAt(0) != '/') path = "/" + path;	// (Work:... from the command line)
        return new File(path.substring(0, path.length() - "start.jar".length()) + ".").getAbsoluteFile().toPath().normalize().toFile();
    }

    private static void set(String name, String value) {
        if(System.getProperty(name) == null) System.setProperty(name, value);
    }

    public static void main(String[] args) throws Exception {
        File home = home(), netbeans = new File(home, "netbeans"), user = new File(home, "user");
        StringBuilder clusters = new StringBuilder();

        if(!new File(netbeans, "platform").exists() || new File(home, Holen.STATE).exists()) {
            System.out.println("NetBeans fehlt noch. NetBeansHolen in der Schublade NetBeans-29 holt es, siehe NetBeans.txt");
            System.out.println("NetBeans is still missing. NetBeansHolen in the drawer NetBeans-29 fetches it, see NetBeans.txt");
            System.exit(10);
        }
        for(String c : new String[] { "nb", "ide", "extide", "java" }) clusters.append(clusters.length() > 0 ? File.pathSeparator : "").append(new File(netbeans, c));
        set("jdk.home", new File(System.getProperty("java.home")).toPath().toRealPath().toString());	// (NetBeans does not find /PROGDIR:)
        set("netbeans.home", new File(netbeans, "platform").getPath());
        set("netbeans.dirs", clusters.toString());
        set("netbeans.user", user.getPath());
        set("netbeans.default_userdir_root", home.getPath());
        set("netbeans.projects.dir", new File(home, "Projects").getPath());
        new File(home, "Projects").mkdirs();
        tools(netbeans, user);
        try { Index.install(new File(home, "index.zip"), new File(System.getProperty("jdk.home")), new File(user, "cache")); }
        catch(IOException e) { System.out.println("index.zip: " + e); }	// (NetBeans makes its own)

        String[] own = { "--branding", "nb", "--nosplash", "--cachedir", new File(user, "cache").getPath() };
        String[] all = java.util.Arrays.copyOf(own, own.length + args.length);
        System.arraycopy(args, 0, all, own.length, args.length);
        Class.forName("org.netbeans.Main").getMethod("main", String[].class).invoke(null, (Object)all);
    }

    /** The tools of a JDK: Ant compiles with the compiler of JAmiga, as there is no javac */
    private static void tools(File netbeans, File user) throws IOException {
        File from = new File(System.getProperty("java.home"), "ecj.jar"), to = new File(netbeans, "extide/ant/lib/ecj.jar");
        File settings = new File(user, "build.properties");

        if(from.isFile() && to.length() != from.length()) Files.copy(from.toPath(), to.toPath(), java.nio.file.StandardCopyOption.REPLACE_EXISTING);
        // NetBeans looks for these, JAmiga starts the real ones (java.lang.ProcessImpl)
        for(String tool : new String[] { "java", "javac" }) {
            File file = new File(System.getProperty("java.home"), "bin/" + tool);
            if(!file.exists()) {
                file.getParentFile().mkdirs();
                Files.writeString(file.toPath(), "Echo \"Only for NetBeans. The program is " + tool + " in the drawer above.\"\n");
            }
        }
        if(!settings.exists()) {
            user.mkdirs();
            Files.writeString(settings.toPath(), "build.compiler=org.eclipse.jdt.core.JDTCompilerAdapter\n");
        }
    }
}
