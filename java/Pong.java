// Pong.java

import java.awt.Color;
import java.awt.Graphics2D;
import java.awt.RenderingHints;
import java.awt.image.BufferedImage;
import javax.swing.ImageIcon;

public class Pong extends Game {

    private static final int WIDTH = View.PANEL_WIDTH;
    private static final int HEIGHT = View.PANEL_HEIGHT;
    private static final int TOP_LIMIT = View.HUD_HEIGHT + 2;
    private static final int BALL_SIZE = 14;
    private static final int PADDLE_W = 90;
    private static final int PADDLE_H = 14;
    private static final int PADDLE_Y = HEIGHT - 40;
    private static final int PADDLE_SPEED = 20;
    private static final int POINTS_PER_BOUNCE = 1;
    private static final int PLAYER_LIVES = 3;
    private static final int BALL_START_X = (WIDTH - BALL_SIZE) / 2;
    private static final int BALL_START_Y = TOP_LIMIT + 40;

    Entity ball;
    Entity paddle;
    int speedX, speedY;
    private int bounces = 0;

    public Pong(View view) {
        ball = new Entity(createRoundBall(BALL_SIZE * Entity.RESOLUTION), BALL_START_X, BALL_START_Y);
        paddle = new Entity("Sprites/Pong/paddle.png", (WIDTH - PADDLE_W) / 2, PADDLE_Y, PADDLE_W, PADDLE_H);
        paddle.setLives(PLAYER_LIVES);
        speedX = 3;
        speedY = 3;

        ball.add(view);
        paddle.add(view);
        ball.notifyObserver();
        paddle.notifyObserver();
    }

    private static ImageIcon createRoundBall(int size) {
        BufferedImage img = new BufferedImage(size, size, BufferedImage.TYPE_INT_ARGB);
        Graphics2D g = img.createGraphics();
        g.setRenderingHint(RenderingHints.KEY_ANTIALIASING, RenderingHints.VALUE_ANTIALIAS_ON);
        g.setColor(Color.WHITE);
        g.fillOval(1, 1, size - 2, size - 2);
        g.setColor(new Color(140, 220, 255));
        g.drawOval(1, 1, size - 3, size - 3);
        g.dispose();
        return new ImageIcon(img);
    }

    @Override
    public int getLives() {
        return paddle.getLives();
    }

    // Remet la balle en jeu après la perte d'une vie
    private void resetBall() {
        ball.setX(BALL_START_X);
        ball.setY(BALL_START_Y);
        speedX = 3;
        speedY = 3;
        ball.notifyObserver();
    }

    public Entity getBall() {
        return ball;
    }

    public Entity getPaddle() {
        return paddle;
    }

    @Override
    public void moveRight() {
        int nextX = Math.min(WIDTH - paddle.sizeX() - 4, paddle.getX() + PADDLE_SPEED);
        paddle.move(nextX - paddle.getX(), 0);
    }

    @Override
    public void moveLeft() {
        int nextX = Math.max(4, paddle.getX() - PADDLE_SPEED);
        paddle.move(nextX - paddle.getX(), 0);
    }

    @Override
    public void tick() {
        moveBall();
    }

    public void moveBall() {
        if (!alive || isPause()) {
            return;
        }

        ball.move(speedX, speedY);

        // Rebonds sur les bords gauche, droit et haut
        if (ball.getX() <= 2) {
            ball.setX(2);
            speedX = Math.abs(speedX);
        } else if (ball.getX() + ball.sizeX() >= WIDTH - 2) {
            ball.setX(WIDTH - 2 - ball.sizeX());
            speedX = -Math.abs(speedX);
        }

        if (ball.getY() <= TOP_LIMIT) {
            ball.setY(TOP_LIMIT);
            speedY = Math.abs(speedY);
        }

        // Rebond sur le paddle (uniquement quand la balle descend)
        if (speedY > 0 && ball.collides(paddle)) {
            ball.setY(paddle.getY() - ball.sizeY());
            speedY = -Math.abs(speedY);

            // Angle de renvoi léger selon l'endroit de l'impact
            int ballCenter = ball.getX() + ball.sizeX() / 2;
            int paddleCenter = paddle.getX() + paddle.sizeX() / 2;
            int offset = (ballCenter - paddleCenter) / 10;
            if (offset == 0) {
                offset = (speedX >= 0) ? 2 : -2;
            }
            speedX = Math.max(-5, Math.min(5, offset));

            bounces++;
            addScore(POINTS_PER_BOUNCE);
            if (bounces >= 5) {
                endGame("WIN");
                return;
            }
        }

        // Balle passée sous la raquette : le joueur perd une vie
        if (ball.getY() > HEIGHT) {
            paddle.loseLife();
            if (paddle.isalive()) {
                resetBall();
                notifyObserver(); // Met à jour les vies affichées
            } else {
                ball.kill();
                endGame("LOST");
            }
        }
    }
}