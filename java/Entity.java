// Entity.java

import java.awt.Color;
import java.awt.Graphics2D;
import java.awt.Image;
import java.awt.image.BufferedImage;
import javax.swing.ImageIcon;

public class Entity extends Observable {

    // Les images sont stockées RESOLUTION fois plus grandes que la taille logique
    // de l'entité, pour rester nettes quand la fenêtre est agrandie.
    public static final int RESOLUTION = 2;

    private int x, y;
    private ImageIcon image;
    private volatile boolean alive = true;
    private volatile int lives = 1; // une seule vie par défaut

    // Constructeur complet avec redimensionnement
    public Entity(String imgPath, int x, int y, int width, int height) {
        this.x = x;
        this.y = y;
        this.alive = true;

        int imgWidth = width * RESOLUTION;
        int imgHeight = height * RESOLUTION;
        ImageIcon originalIcon;
        // Recherche dans le classpath ou dans le dossier courant
        if (getClass().getResource(imgPath) != null) {
            originalIcon = new ImageIcon(getClass().getResource(imgPath));
        } else if (getClass().getResource("/" + imgPath) != null) {
            originalIcon = new ImageIcon(getClass().getResource("/" + imgPath));
        } else {
            originalIcon = new ImageIcon(imgPath);
        }

        if (originalIcon.getIconWidth() > 0 && originalIcon.getIconHeight() > 0) {
            Image scaledImg = originalIcon.getImage().getScaledInstance(imgWidth, imgHeight, Image.SCALE_SMOOTH);
            this.image = new ImageIcon(scaledImg);
        } else {
            // Image de secours si le fichier PNG est manquant
            BufferedImage fallback = new BufferedImage(imgWidth, imgHeight, BufferedImage.TYPE_INT_ARGB);
            Graphics2D g = fallback.createGraphics();
            g.setColor(Color.DARK_GRAY);
            g.fillRect(0, 0, imgWidth, imgHeight);
            g.dispose();
            this.image = new ImageIcon(fallback);
        }
    }

    // Constructeur 3 arguments pour compatibilité directe
    public Entity(String imgPath, int x, int y) {
        this(imgPath, x, y, 30, 20); // dimensions par défaut adaptées au jeu
    }

    // Constructeur surchargé prenant une ImageIcon directement (pour les traînées de Tron)
    public Entity(ImageIcon image, int x, int y) {
        this.x = x;
        this.y = y;
        this.alive = true;
        this.image = image;
    }

    public ImageIcon getimage() {
        return image;
    }

    // Setter pour changer l'image de la moto lors d'un virage
    public void setImage(ImageIcon image) {
        this.image = image;
    }

    public int getX() {
        return x;
    }

    public int getY() {
        return y;
    }

    public void setX(int x) {
        this.x = x;
    }

    public void setY(int y) {
        this.y = y;
    }

    // Taille logique (en coordonnées du jeu, indépendante de la taille de la fenêtre)
    public int sizeX() {
        return (image != null) ? image.getIconWidth() / RESOLUTION : 0;
    }

    public int sizeY() {
        return (image != null) ? image.getIconHeight() / RESOLUTION : 0;
    }

    public boolean isalive() {
        return alive;
    }

    public int getLives() {
        return lives;
    }

    public void setLives(int lives) {
        this.lives = lives;
    }

    // Retire une vie ; l'entité est détruite quand il n'en reste plus
    public void loseLife() {
        lives--;
        if (lives <= 0) {
            kill();
        }
    }

    public void kill() {
        alive = false;
        notifyObserver();
    }

    public void move(int shiftx, int shifty) {
        x += shiftx;
        y += shifty;
        notifyObserver();
    }

    public boolean collides(final Entity e) {
        if (e == null || !this.isalive() || !e.isalive()) {
            return false;
        }
        int xm1 = getX();
        int ym1 = getY();
        int xp1 = getX() + sizeX();
        int yp1 = getY() + sizeY();

        int xm2 = e.getX();
        int ym2 = e.getY();
        int xp2 = e.getX() + e.sizeX();
        int yp2 = e.getY() + e.sizeY();

        return !(xm2 >= xp1 || xm1 >= xp2 || ym2 >= yp1 || ym1 >= yp2);
    }
}