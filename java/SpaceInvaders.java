// SpaceInvaders.java

import java.util.List;
import java.util.concurrent.CopyOnWriteArrayList;

public class SpaceInvaders extends Game implements Runnable {

    private static final int WIDTH = View.PANEL_WIDTH;
    private static final int TOP_LIMIT = View.HUD_HEIGHT + 4;
    private static final int PLAYER_W = 42;
    private static final int PLAYER_H = 28;
    private static final int PLAYER_Y = View.PANEL_HEIGHT - 48;
    private static final int BULLET_MAX_Y = View.PANEL_HEIGHT - 20;
    private static final long FIRE_COOLDOWN_MS = 250;
    private static final int MAX_ENEMY_BULLETS = 4;
    private static final int POINTS_PER_ENEMY = 10;
    private static final int PLAYER_LIVES = 3;

    private View view;
    private Sprite playerSprite;
    private Enemies enemies;
    private List<Bullet> bullets = new CopyOnWriteArrayList<>();
    private static final double MIN_SHOOT_PROBABILITY = 0.001;
    private static final double MAX_SHOOT_PROBABILITY = 0.004;
    private int startLowestY; // position initiale du bas du bloc ennemi
    private long lastShotTime = 0;

    public SpaceInvaders(View view) {
        this.view = view;

        // 1. Vaisseau du joueur centré en bas
        playerSprite = new Sprite("Sprites/SpaceInvaders/ship.png", (WIDTH - PLAYER_W) / 2, PLAYER_Y, PLAYER_W, PLAYER_H, WIDTH);
        playerSprite.setLives(PLAYER_LIVES);
        playerSprite.add(view);
        playerSprite.notifyObserver();

        // 2. Formation ennemie (3 rangées x 6 colonnes)
        enemies = new Enemies(WIDTH, PLAYER_Y, this);
        for (Entity enemy : enemies.getList()) {
            enemy.add(view);
            enemy.notifyObserver();
        }
        startLowestY = enemies.getLowestY();
        new Thread(enemies).start();

        // 3. Thread principal de SpaceInvaders
        new Thread(this).start();
    }

    @Override
    public int getLives() {
        return playerSprite.getLives();
    }

    @Override
    public void moveLeft() {
        if (playerSprite != null && playerSprite.isalive()) {
            playerSprite.moveLeft();
        }
    }

    @Override
    public void moveRight() {
        if (playerSprite != null && playerSprite.isalive()) {
            playerSprite.moveRight();
        }
    }

    @Override
    public void launchPlayerBullet() {
        long now = System.currentTimeMillis();
        if (playerSprite != null && playerSprite.isalive() && now - lastShotTime >= FIRE_COOLDOWN_MS) {
            lastShotTime = now;
            int bx = playerSprite.getX() + (playerSprite.sizeX() - 6) / 2;
            int by = playerSprite.getY() - 16;
            launchBullet(bx, by, -7);
        }
    }

    private void launchBullet(final int x, final int y, final int speed) {
        Bullet bullet = new Bullet(speed, "Sprites/SpaceInvaders/bullet.png", x, y, TOP_LIMIT, BULLET_MAX_Y, this);
        bullet.add(view);
        bullet.notifyObserver();
        bullets.add(bullet);

        new Thread(bullet).start();
    }

    // Probabilité de tir par ennemi : augmente quand le bloc se rapproche du joueur
    private double shootProbability() {
        double progress = (double) (enemies.getLowestY() - startLowestY) / (PLAYER_Y - startLowestY);
        progress = Math.max(0, Math.min(1, progress));
        return MIN_SHOOT_PROBABILITY + progress * (MAX_SHOOT_PROBABILITY - MIN_SHOOT_PROBABILITY);
    }

    public void launchEnemyBullet() {
        int activeEnemyBullets = 0;
        for (Bullet b : bullets) {
            if (b.getSpeed() > 0 && b.isalive()) {
                activeEnemyBullets++;
            }
        }
        if (activeEnemyBullets >= MAX_ENEMY_BULLETS) {
            return;
        }

        double probability = shootProbability();
        for (Entity enemy : enemies.getList()) {
            if (activeEnemyBullets >= MAX_ENEMY_BULLETS) {
                break;
            }
            if (enemy.isalive() && Math.random() < probability) {
                int bx = enemy.getX() + (enemy.sizeX() - 6) / 2;
                int by = enemy.getY() + enemy.sizeY();
                launchBullet(bx, by, 4);
                activeEnemyBullets++;
            }
        }
    }

    public void collisions() {
        for (Bullet bullet : bullets) {
            if (!bullet.isalive() || bullet.isOutOfZone()) {
                bullet.kill();
                bullets.remove(bullet);
                continue;
            }

            // Tir ennemi -> joueur
            if (playerSprite != null && bullet.getSpeed() > 0 && bullet.collides(playerSprite)) {
                playerSprite.loseLife();
                removeEnemyBullets(); // Évite de perdre plusieurs vies d'un coup
                notifyObserver();     // Met à jour les vies affichées
                return;
            }

            // Tir joueur -> ennemi
            if (bullet.getSpeed() < 0) {
                for (Entity enemy : enemies.getList()) {
                    if (bullet.collides(enemy)) {
                        enemy.loseLife();
                        bullet.kill();
                        bullets.remove(bullet);
                        if (!enemy.isalive()) {
                            enemies.getList().remove(enemy);
                            addScore(POINTS_PER_ENEMY);
                        }
                        break;
                    }
                }
            }
        }
    }

    @Override
    public void run() {
        while (alive) {
            try {
                Thread.sleep(15);
                if (!isPause()) {
                    launchEnemyBullet();
                    collisions();

                    if (enemies.getList().isEmpty()) {
                        stopAllEntities();
                        endGame("WIN");
                    } else if (playerSprite == null || !playerSprite.isalive()) {
                        stopAllEntities();
                        endGame("LOST");
                    } else {
                        for (Entity enemy : enemies.getList()) {
                            if (enemy.getY() + enemy.sizeY() >= playerSprite.getY()) {
                                stopAllEntities();
                                endGame("LOST");
                                break;
                            }
                        }
                    }
                }
            } catch (InterruptedException e) {
                Thread.currentThread().interrupt();
                break;
            }
        }
    }

    private void removeEnemyBullets() {
        for (Bullet b : bullets) {
            if (b.getSpeed() > 0) {
                b.kill();
                bullets.remove(b);
            }
        }
    }

    private void stopAllEntities() {
        enemies.kill();
        for (Bullet b : bullets) {
            b.kill();
        }
        bullets.clear();
    }
}