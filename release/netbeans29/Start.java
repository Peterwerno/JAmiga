// Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).

import java.io.File;
import java.io.IOException;
import java.nio.file.Files;

/** Starts NetBeans 29, as its own start program does on other systems. */
public class Start {
    /** The drawer of start.jar */
    static File home() {
        String path = System.getProperty("java.class.path");

        return new File(path.substring(0, path.length() - "start.jar".length()) + ".").getAbsoluteFile().toPath().normalize().toFile();
    }

    private static void set(String name, String value) {
        if(System.getProperty(name) == null) System.setProperty(name, value);
    }

    public static void main(String[] args) throws Exception {
        File home = home(), user = new File(home, "user");
        StringBuilder clusters = new StringBuilder();

        if(!new File(home, "platform").exists() || new File(home, Holen.STATE).exists()) {
            System.out.println("NetBeans fehlt noch. Execute NetBeansHolen holt es, siehe NetBeans.txt");
            System.out.println("NetBeans is still missing. Execute NetBeansHolen fetches it, see NetBeans.txt");
            System.exit(10);
        }
        for(String c : new String[] { "nb", "ide", "extide", "java" }) clusters.append(clusters.length() > 0 ? File.pathSeparator : "").append(new File(home, c));
        set("jdk.home", System.getProperty("java.home"));
        set("netbeans.home", new File(home, "platform").getPath());
        set("netbeans.dirs", clusters.toString());
        set("netbeans.user", user.getPath());
        set("netbeans.default_userdir_root", home.getPath());
        set("netbeans.projects.dir", new File(home, "Projects").getPath());
        new File(home, "Projects").mkdirs();
        compiler(home, user);

        String[] all = new String[args.length + 3];
        all[0] = "--nosplash";
        all[1] = "--cachedir";
        all[2] = new File(user, "cache").getPath();
        System.arraycopy(args, 0, all, 3, args.length);
        Class.forName("org.netbeans.Main").getMethod("main", String[].class).invoke(null, (Object)all);
    }

    /** Ant compiles with the compiler of JAmiga, there is no javac of the JDK */
    private static void compiler(File home, File user) throws IOException {
        File from = new File(System.getProperty("java.home"), "ecj.jar"), to = new File(home, "extide/ant/lib/ecj.jar");
        File settings = new File(user, "build.properties");

        if(from.isFile() && to.length() != from.length()) Files.copy(from.toPath(), to.toPath(), java.nio.file.StandardCopyOption.REPLACE_EXISTING);
        if(!settings.exists()) {
            user.mkdirs();
            Files.writeString(settings.toPath(), "build.compiler=org.eclipse.jdt.core.JDTCompilerAdapter\n");
        }
    }
}
