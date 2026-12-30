// Enemies.java

import java.util.List;
import java.util.concurrent.CopyOnWriteArrayList;

public class Enemies implements Runnable {

    private List<Entity> sprites;
    private int maxPositionX;
    private int maxPositionY;
    private Game game;
    private int speed = 2;
    private static final int MAX_SPEED = 5;
    private volatile boolean alive = true;
    private int direction = 1;
    private int stepY = 18;
    private static final int ENEMY_LIVES = 1;

    public Enemies(int maxPositionX, int maxPositionY, Game game) {
        this.maxPositionX = maxPositionX;
        this.maxPositionY = maxPositionY;
        this.game = game;
        this.sprites = new CopyOnWriteArrayList<>();

        // 3 rangées x 6 colonnes centrées sur 480 px
        int startX = 48;
        int startY = View.HUD_HEIGHT + 20;
        int spacingX = 64;
        int spacingY = 38;
        for (int row = 0; row < 3; row++) {
            for (int col = 0; col < 6; col++) {
                Entity enemy = new Entity("Sprites/SpaceInvaders/alien.png",
                        startX + col * spacingX,
                        startY + row * spacingY,
                        32, 24);
                enemy.setLives(ENEMY_LIVES);
                sprites.add(enemy);
            }
        }
    }

    public Enemies(int maxPositionX, int maxPositionY) {
        this(maxPositionX, maxPositionY, null);
    }

    public int getSpeed() {
        return speed;
    }

    public List<Entity> getList() {
        return sprites;
    }

    // Ordonnée du bas de l'ennemi le plus proche du joueur
    public int getLowestY() {
        int lowest = 0;
        for (Entity e : sprites) {
            lowest = Math.max(lowest, e.getY() + e.sizeY());
        }
        return lowest;
    }

    public boolean isalive() {
        return alive && !sprites.isEmpty();
    }

    public void kill() {
        alive = false;
        for (Entity e : sprites) {
            e.kill();
        }
    }

    public void move() {
        boolean hitWall = false;

        for (Entity e : sprites) {
            if (direction == 1 && e.getX() + e.sizeX() >= maxPositionX - 10) {
                hitWall = true;
                break;
            } else if (direction == -1 && e.getX() <= 10) {
                hitWall = true;
                break;
            }
        }

        if (hitWall) {
            direction = -direction;
            // Le bloc accélère à chaque bord touché (vitesse plafonnée)
            if (speed < MAX_SPEED) {
                speed++;
            }
            for (Entity e : sprites) {
                e.move(0, stepY);
            }
        } else {
            for (Entity e : sprites) {
                e.move(direction * speed, 0);
            }
        }
    }

    @Override
    public void run() {
        while (isalive() && (game == null || game.isAlive())) {
            try {
                Thread.sleep(30);
                if (game == null || !game.isPause()) {
                    move();
                }
            } catch (InterruptedException e) {
                Thread.currentThread().interrupt();
                break;
            }
        }
    }
}