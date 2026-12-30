// Controller.java

import java.awt.event.ActionEvent;
import java.awt.event.ActionListener;
import java.awt.event.KeyEvent;
import java.awt.event.KeyListener;
import javax.swing.Timer;

public class Controller implements KeyListener, ActionListener {

    private View view;
    private Game game;
    private Timer timer;

    public Controller(View view) {
        this.view = view;
        this.view.addListeners(this); // Délégation de l'ajout des listeners à la vue
        this.timer = new Timer(10, this);
        this.timer.start();
    }

    @Override
    public void actionPerformed(ActionEvent event) {
        // 1. Gestion du clic sur le bouton Play / Pause
        if (event.getSource() == view.getButton()) {
            if (game == null || !game.isAlive()) {
                // Nettoyage de l'écran avant de lancer une nouvelle partie
                view.resetView();

                // Récupération du jeu sélectionné dans la JComboBox
                String selected = view.getTypeGame().toUpperCase();
                TypeGame type = TypeGame.valueOf(selected);

                // Création du jeu via la fabrique (Factory Method)
                this.game = GameFactory.createGame(type, view);

                // Enregistrement de la View pour détecter la fin de partie (WIN / LOST)
                if (this.game != null) {
                    this.game.add(view);
                    this.game.notifyObserver(); // Affiche le score et les vies de départ
                }

                view.getButton().setText("Pause");
            } else {
                // Bascule Play / Pause si une partie est en cours
                game.togglePlayPause();
                view.getButton().setText(game.isPause() ? "Play" : "Pause");
            }
        } // 2. Le Timer cadence le jeu en cours, quel qu'il soit
        else if (event.getSource() == timer) {
            if (game != null && game.isAlive() && !game.isPause()) {
                game.tick();
            }
        }
    }

    @Override
    public void keyPressed(KeyEvent kev) {
        if (game == null || !game.isAlive() || game.isPause()) {
            return;
        }

        switch (kev.getKeyCode()) {
            case KeyEvent.VK_LEFT:
                game.moveLeft();
                break;
            case KeyEvent.VK_RIGHT:
                game.moveRight();
                break;
            case KeyEvent.VK_UP:
                game.moveUp();
                break;
            case KeyEvent.VK_DOWN:
                game.moveDown();
                break;
            case KeyEvent.VK_SPACE:
                game.launchPlayerBullet();
                break;
        }
    }

    @Override
    public void keyReleased(KeyEvent e) {
    }

    @Override
    public void keyTyped(KeyEvent e) {
    }
}
