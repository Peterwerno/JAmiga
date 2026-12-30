/*
 * Plauderei.java - people on several computers talk to each other
 *
 * The first program opens the room, all others go into it. An example for RMI
 * (remote calls): the programs call methods of objects in other programs. It
 * runs with JAmiga and with the Java of a PC, and both can talk to each other.
 *
 * Usage: java Plauderei [name [computer]]
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

import java.awt.*;
import java.awt.event.*;
import java.rmi.*;
import java.rmi.registry.*;
import java.rmi.server.ExportException;
import java.rmi.server.UnicastRemoteObject;
import java.util.*;

public class Plauderei extends Frame implements ActionListener {
    /** The texts in the language of the user, examples/texte */
    static final Texte T = new Texte("Plauderei");
    /** (1099 is the usual one, and may be in use) */
    static final int PORT = 1100;

    /** What the room can do for the guests */
    public interface Raum extends Remote {
        void herein(Gast gast, String name) throws RemoteException;
        void hinaus(Gast gast) throws RemoteException;
        void sagen(Gast gast, String text) throws RemoteException;
    }

    /** What a guest can do for the room */
    public interface Gast extends Remote {
        void zeigen(String zeile) throws RemoteException;
        void zu() throws RemoteException;
    }

    static class RaumImpl extends UnicastRemoteObject implements Raum {
        /** Gast -> name */
        private final Map gaeste = new LinkedHashMap();

        RaumImpl() throws RemoteException {
            super(PORT);
        }

        public void herein(Gast gast, String name) {
            String da = "";
            synchronized(gaeste) {
                for(Iterator i = gaeste.values().iterator(); i.hasNext(); ) da += (da.length() == 0 ? "" : ", ") + i.next();
                gaeste.put(gast, name);
            }
            if(da.length() == 0) da = T.get("nobody");
            anAlle("* " + T.get("comesIn", name, da));
        }

        public void hinaus(Gast gast) {
            String name;
            synchronized(gaeste) {
                name = (String)gaeste.remove(gast);
            }
            if(name != null) anAlle("* " + T.get("leaves", name));
        }

        public void sagen(Gast gast, String text) {
            String name;
            synchronized(gaeste) {
                name = (String)gaeste.get(gast);
            }
            if(name != null) anAlle(name + ": " + text);
        }

        /** Calls every guest; one that does not answer has gone */
        private void anAlle(String zeile) {
            Object[] alle;
            synchronized(gaeste) {
                alle = gaeste.keySet().toArray();
            }
            for(int i = 0; i < alle.length; i++) {
                try {
                    ((Gast)alle[i]).zeigen(zeile);
                }
                catch(RemoteException e) {
                    hinaus((Gast)alle[i]);
                }
            }
        }

        void schliessen() {
            Object[] alle;
            synchronized(gaeste) {
                alle = gaeste.keySet().toArray();
            }
            for(int i = 0; i < alle.length; i++) {
                try {
                    ((Gast)alle[i]).zu();
                }
                catch(RemoteException e) {
                }
            }
        }
    }

    class GastImpl extends UnicastRemoteObject implements Gast {
        GastImpl() throws RemoteException {
        }

        public void zeigen(String zeile) {
            text.append(zeile + "\n");
        }

        public void zu() {
            zeigen("* " + T.get("closed"));
            offen = false;
        }
    }

    private final TextArea text = new TextArea("", 12, 50, TextArea.SCROLLBARS_VERTICAL_ONLY);
    private final TextField eingabe = new TextField(50);
    private Gast ich;
    private RaumImpl eigener;
    private Raum raum;
    private volatile boolean offen;

    Plauderei(String name) {
        super(T.get("title") + ": " + name);
        text.setEditable(false);
        add(text, BorderLayout.CENTER);
        add(eingabe, BorderLayout.SOUTH);
        eingabe.addActionListener(this);
        addWindowListener(new WindowAdapter() {
            public void windowClosing(WindowEvent e) {
                ende();
            }
        });
        pack();
        show();
        eingabe.requestFocus();
    }

    private void hinein(String name, String rechner) throws RemoteException {
        // (Two programs that start at the same time: the second one finds the
        // port in use, or the registry without the room, and tries again)
        for(int i = 0; raum == null; i++) {
            try {
                raum = (Raum)LocateRegistry.getRegistry(rechner, PORT).lookup("raum");
            }
            catch(NotBoundException e) {
                if(i == 20) throw new RemoteException("no room", e);
                warten();
            }
            catch(RemoteException e) {
                if(rechner != null || i == 20) throw e;
                try {
                    // Nobody is there: this program opens the room
                    oeffnen();
                }
                catch(ExportException x) {
                    warten();
                }
            }
        }
        ich = new GastImpl();
        raum.herein(ich, name);
        offen = true;
    }

    /** Something is wrong: the window stays open and shows it */
    private void fehler(Throwable e) {
        System.err.println("Plauderei: " + e);
        text.append("* " + T.get("fails", e) + "\n");
    }

    private void oeffnen() throws RemoteException {
        Registry r = LocateRegistry.createRegistry(PORT);
        eigener = new RaumImpl();
        r.rebind("raum", eigener);
        raum = eigener;
        text.append("* " + T.get("open") + "\n");
    }

    private static void warten() {
        try {
            Thread.sleep(500);
        }
        catch(InterruptedException e) {
        }
    }

    public void actionPerformed(ActionEvent e) {
        String s = eingabe.getText().trim();
        eingabe.setText("");
        if(s.length() == 0 || !offen) return;
        try {
            raum.sagen(ich, s);
        }
        catch(RemoteException x) {
            text.append("* " + T.get("silent") + "\n");
        }
    }

    private void ende() {
        setVisible(false);
        try {
            if(offen) raum.hinaus(ich);
        }
        catch(RemoteException e) {
        }
        if(eigener != null) eigener.schliessen();
        System.exit(0);
    }

    public static void main(String[] args) {
        String name = args.length > 0 ? args[0] : T.get("guest", "" + System.currentTimeMillis() / 1000 % 1000);
        Plauderei p = new Plauderei(name);
        try {
            p.hinein(name, args.length > 1 ? args[1] : null);
        }
        catch(Throwable e) {
            p.fehler(e);
        }
    }
}
