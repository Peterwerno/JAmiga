/*
 * Tresor.java - locks a file with a password and opens it again
 * (javax.crypto), and shows what is in a file with keys and certificates
 * (java.security.KeyStore: JKS, JCEKS or PKCS #12).
 *
 * Java 1.4 source level.
 *
 *   java Tresor zu <file> <locked file> [<password>]
 *   java Tresor auf <locked file> <file> [<password>]
 *   java Tresor zeige <key store> [<password>]
 *
 * The locked file: "TRESOR1", the number of rounds (4 bytes), salt (16),
 * start vector (16), the text (AES with 128 bits, CBC), and HmacSHA1 of
 * everything before. Both keys come from the password with PBKDF2.
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

import java.io.*;
import java.security.*;
import java.security.cert.X509Certificate;
import java.text.DateFormat;
import java.util.Date;
import java.util.Enumeration;
import javax.crypto.*;
import javax.crypto.spec.*;

public class Tresor {
    /** The texts in the language of the user, examples/texte */
    static final Texte T = new Texte("Tresor");
    private static final byte[] MARK = { 'T', 'R', 'E', 'S', 'O', 'R', '1' };
    private static final int CHECK = 20;

    /** 16 bytes for AES, 20 for the check */
    static byte[] keys(char[] password, byte[] salt, int rounds) throws GeneralSecurityException {
        return SecretKeyFactory.getInstance("PBKDF2WithHmacSHA1").generateSecret(new PBEKeySpec(password, salt, rounds, 8 * 36)).getEncoded();
    }

    /** As many rounds as this computer does in about two seconds: the more, the longer it takes to guess */
    static int rounds() throws GeneralSecurityException {
        keys(new char[] { 'x' }, new byte[16], 1);
        long start = System.currentTimeMillis();
        keys(new char[] { 'x' }, new byte[16], 200);
        long time = Math.max(1, System.currentTimeMillis() - start);
        return (int) Math.max(1000, Math.min(20000, 400000 / time));
    }

    static void close(String from, String to, char[] password) throws IOException, GeneralSecurityException {
        byte[] salt = new byte[16], iv = new byte[16];
        SecureRandom random = new SecureRandom();
        random.nextBytes(salt);
        random.nextBytes(iv);
        int rounds = rounds();
        byte[] keys = keys(password, salt, rounds);
        Cipher cipher = Cipher.getInstance("AES/CBC/PKCS5Padding");
        cipher.init(Cipher.ENCRYPT_MODE, new SecretKeySpec(keys, 0, 16, "AES"), new IvParameterSpec(iv));
        Mac mac = Mac.getInstance("HmacSHA1");
        mac.init(new SecretKeySpec(keys, 16, 20, "HmacSHA1"));

        InputStream in = new FileInputStream(from);
        try {
            DataOutputStream out = new DataOutputStream(new BufferedOutputStream(new FileOutputStream(to)));
            try {
                ByteArrayOutputStream head = new ByteArrayOutputStream();
                DataOutputStream h = new DataOutputStream(head);
                h.write(MARK);
                h.writeInt(rounds);
                h.write(salt);
                h.write(iv);
                write(out, mac, head.toByteArray());
                byte[] buffer = new byte[8192];
                int n;
                while ((n = in.read(buffer)) > 0) write(out, mac, cipher.update(buffer, 0, n));
                write(out, mac, cipher.doFinal());
                out.write(mac.doFinal());
            } finally {
                out.close();
            }
        } finally {
            in.close();
        }
    }

    private static void write(OutputStream out, Mac mac, byte[] b) throws IOException {
        if (b == null) return;
        mac.update(b);
        out.write(b);
    }

    static void open(String from, String to, char[] password) throws IOException, GeneralSecurityException {
        File file = new File(from);
        long left = file.length() - MARK.length - 36 - CHECK;
        byte[] head = new byte[MARK.length + 36];
        // First the check, and only then the text
        Cipher cipher = null;
        OutputStream out = null;
        try {
            for (int pass = 0; pass < 2; pass++) {
                DataInputStream in = new DataInputStream(new BufferedInputStream(new FileInputStream(file)));
                try {
                    if (left < 16) throw new IOException(T.get("notVault", from));
                    in.readFully(head);
                    Mac mac = null;
                    if (pass == 0) {
                        DataInputStream h = new DataInputStream(new ByteArrayInputStream(head));
                        for (int i = 0; i < MARK.length; i++)
                            if (h.readByte() != MARK[i]) throw new IOException(T.get("notVault", from));
                        int rounds = h.readInt();
                        // (a changed file must not keep the Amiga busy for days)
                        if (rounds < 1 || rounds > 1000000) throw new IOException(T.get("damaged", from));
                        byte[] salt = new byte[16], iv = new byte[16];
                        h.readFully(salt);
                        h.readFully(iv);
                        byte[] keys = keys(password, salt, rounds);
                        cipher = Cipher.getInstance("AES/CBC/PKCS5Padding");
                        cipher.init(Cipher.DECRYPT_MODE, new SecretKeySpec(keys, 0, 16, "AES"), new IvParameterSpec(iv));
                        mac = Mac.getInstance("HmacSHA1");
                        mac.init(new SecretKeySpec(keys, 16, 20, "HmacSHA1"));
                        mac.update(head);
                    } else {
                        out = new BufferedOutputStream(new FileOutputStream(to));
                    }
                    byte[] buffer = new byte[8192];
                    for (long todo = left; todo > 0;) {
                        int n = (int) Math.min(todo, buffer.length);
                        in.readFully(buffer, 0, n);
                        todo -= n;
                        if (pass == 0) {
                            mac.update(buffer, 0, n);
                        } else {
                            byte[] b = cipher.update(buffer, 0, n);
                            if (b != null) out.write(b);
                        }
                    }
                    if (pass == 0) {
                        byte[] check = new byte[CHECK];
                        in.readFully(check);
                        if (!MessageDigest.isEqual(check, mac.doFinal()))
                            throw new IOException(T.get("wrong"));
                    } else {
                        out.write(cipher.doFinal());
                    }
                } finally {
                    in.close();
                }
            }
        } finally {
            if (out != null) out.close();
        }
    }

    static void show(String file, char[] password) throws IOException, GeneralSecurityException {
        PushbackInputStream in = new PushbackInputStream(new BufferedInputStream(new FileInputStream(file)));
        KeyStore store;
        try {
            // JCEKS begins with CE, JKS with FE, PKCS #12 with 30
            int first = in.read();
            if (first >= 0) in.unread(first);
            store = KeyStore.getInstance(first == 0xce ? "JCEKS" : first == 0x30 ? "PKCS12" : "JKS");
            store.load(in, password);
        } finally {
            in.close();
        }
        System.out.println(T.get("entries", file, store.getType(), "" + store.size()));
        for (Enumeration e = store.aliases(); e.hasMoreElements();) {
            String name = (String) e.nextElement();
            java.security.cert.Certificate[] chain = store.getCertificateChain(name);
            java.security.cert.Certificate c = store.getCertificate(name);
            System.out.println(name + ": " + (store.isCertificateEntry(name) ? T.get("certificate") : chain == null ? T.get("secretKey") : T.get("keyWith", "" + chain.length)));
            if (c instanceof X509Certificate) {
                X509Certificate x = (X509Certificate) c;
                System.out.println("  " + T.get("subject", x.getSubjectX500Principal()));
                System.out.println("  " + T.get("issuer", x.getIssuerX500Principal()));
                System.out.println("  " + c.getPublicKey().getAlgorithm() + ", " + x.getSigAlgName() + ", " + T.get("valid", DateFormat.getDateTimeInstance().format(x.getNotAfter()))
                    + (x.getNotAfter().before(new Date()) ? " (" + T.get("expired") + ")" : ""));
            }
        }
    }

    public static void main(String[] args) throws Exception {
        // The words of the usage are German or English
        if (args.length > 0) args[0] = args[0].equals("close") ? "zu" : args[0].equals("open") ? "auf" : args[0].equals("show") ? "zeige" : args[0];
        boolean show = args.length > 0 && args[0].equals("zeige");
        int files = show ? 1 : 2;
        if (args.length < 1 + files || args.length > 2 + files || !show && !args[0].equals("zu") && !args[0].equals("auf")) {
            System.out.println(T.get("usage"));
            return;
        }
        String password;
        if (args.length == 2 + files) {
            password = args[1 + files];
        } else {
            System.out.print(T.get("password"));
            System.out.flush();
            password = new BufferedReader(new InputStreamReader(System.in)).readLine();
            if (password == null) return;
        }
        try {
            long start = System.currentTimeMillis();
            if (show) {
                show(args[1], password.toCharArray());
                return;
            }
            if (new File(args[1]).getCanonicalFile().equals(new File(args[2]).getCanonicalFile())) {
                System.out.println(T.get("twoFiles"));
                return;
            }
            if (args[0].equals("zu")) close(args[1], args[2], password.toCharArray());
            else open(args[1], args[2], password.toCharArray());
            System.out.println(T.get("written", args[2], "" + new File(args[2]).length(), "" + (System.currentTimeMillis() - start)));
        } catch (IOException e) {
            System.out.println(T.get("error", e.getMessage()));
        } catch (GeneralSecurityException e) {
            System.out.println(T.get("error", e.getMessage()));
        }
    }
}
