/* Uebersetzen: SYS:javac Hallo.java    Starten: SYS:java Hallo */
public class Hallo {
    public static void main(String[] args) {
        int summe = 0;
        for (int i = 1; i <= 100; i++) summe += i;
        System.out.println("Hallo Amiga, die Summe von 1 bis 100 ist " + summe);
    }
}
