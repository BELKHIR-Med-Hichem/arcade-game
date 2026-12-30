// Main.java

import javax.swing.SwingUtilities;

public class Main {

    public static void main(String[] args) {
        // Swing doit être créé et manipulé dans son propre thread (EDT)
        SwingUtilities.invokeLater(() -> new Controller(new View()));
    }
}
