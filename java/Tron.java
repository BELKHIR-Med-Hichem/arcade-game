// Tron.java

import java.awt.Color;
import java.awt.Graphics2D;
import java.awt.Image;
import java.awt.image.BufferedImage;
import java.util.ArrayList;
import java.util.EnumMap;
import java.util.List;
import java.util.Map;
import javax.swing.ImageIcon;

public class Tron extends Game {

    public enum Direction {
        UP, DOWN, LEFT, RIGHT
    }

    static final int SCALE = 2;     // board.png is drawn SCALE times bigger
    static final int STEP = 4;      // pixels moved per tick
    static final int TRAIL = 4;     // trail thickness (keep = STEP: no gaps)
    static final int HALF = 16;     // half of the bike sprite size
    static final int LOOK = 12;
    // playable area in window pixels (measured on board.png, times SCALE)
    static final int X0 = 7 * SCALE;
    static final int Y0 = 39 * SCALE;
    static final int X1 = 231 * SCALE;
    static final int Y1 = 247 * SCALE;

    private int tickCounter = 0;
    private static final int TICKS_PER_STEP = 3; // 3 * 10 ms = 30 ms par pas

    private int stepCounter = 0;
    private static final int STEPS_PER_POINT = 8; // 8 pas * 4 px = une case de la grille (32 px)
    private static final int BLUE_LIVES = 3;   // joueur
    private static final int YELLOW_LIVES = 1; // ordinateur

    private static boolean isOpposite(Direction a, Direction b) {
        return (a == Direction.UP && b == Direction.DOWN)
                || (a == Direction.DOWN && b == Direction.UP)
                || (a == Direction.LEFT && b == Direction.RIGHT)
                || (a == Direction.RIGHT && b == Direction.LEFT);
    }

    private static class Player {

        Entity moto;
        int cx, cy;                 // CENTER of the bike
        Direction dir, pending;
        final int startX, startY;   // position de départ de chaque manche
        final Direction startDir;
        Map<Direction, ImageIcon> icons = new EnumMap<>(Direction.class);
        List<Entity> trail = new ArrayList<>();
        ImageIcon trailIcon;

        Player(String imgPath, int cx, int cy, Direction start, Color trailColor, int lives) {
            moto = new Entity(imgPath, 0, 0);
            moto.setLives(lives);
            Image base = moto.getimage().getImage();
            icons.put(Direction.RIGHT, rotate(base, 0));
            icons.put(Direction.DOWN, rotate(base, 90));
            icons.put(Direction.LEFT, rotate(base, 180));
            icons.put(Direction.UP, rotate(base, 270));
            startX = cx;
            startY = cy;
            startDir = start;
            moveToStart();

            BufferedImage t = new BufferedImage(TRAIL * Entity.RESOLUTION, TRAIL * Entity.RESOLUTION, BufferedImage.TYPE_INT_ARGB);
            Graphics2D g = t.createGraphics();
            g.setColor(trailColor);
            g.fillRect(0, 0, t.getWidth(), t.getHeight());
            g.dispose();
            trailIcon = new ImageIcon(t);
        }

        void moveToStart() {
            cx = startX;
            cy = startY;
            dir = startDir;
            pending = null;
            moto.setImage(icons.get(dir));
            place();
        }

        void clearTrail() {
            for (Entity seg : trail) {
                seg.kill();
            }
            trail.clear();
        }

        void place() {
            moto.setX(cx - moto.sizeX() / 2);
            moto.setY(cy - moto.sizeY() / 2);
        }

        void setDirection(Direction d) {
            if (!isOpposite(dir, d)) {
                pending = d;
            }
        }

        void applyPending() {
            if (pending != null) {
                dir = pending;
                pending = null;
                moto.setImage(icons.get(dir));
            }
        }

        boolean hits(int x, int y) {
            for (Entity seg : trail) {
                if (seg.getX() == x - TRAIL / 2 && seg.getY() == y - TRAIL / 2) {
                    return true;
                }
            }
            return false;
        }
    }

    private Player blue;
    private Player yellow;
    private Observer observer;
    private boolean gameOver = false;

    public Tron() {
        blue = new Player("Sprites/Tron/blue_moto.png", X0 + 100, Y0 + 140, Direction.RIGHT, Color.CYAN, BLUE_LIVES);
        yellow = new Player("Sprites/Tron/yellow_moto.png", X0 + 348, Y0 + 276, Direction.LEFT, Color.YELLOW, YELLOW_LIVES);
    }

    // Constructeur appelé par GameFactory
    public Tron(View view) {
        this();
        this.observer = view;
        blue.moto.add(view);
        yellow.moto.add(view);
        blue.moto.notifyObserver();
        yellow.moto.notifyObserver();
    }

    @Override
    public int getLives() {
        return blue.moto.getLives();
    }

    public Entity getbluemoto() {
        return blue.moto;
    }

    public Entity getyellowmoto() {
        return yellow.moto;
    }

    public boolean isGameOver() {
        return gameOver;
    }

    public void setObserver(Observer o) {
        this.observer = o;
    }

    public void setBlueDirection(Direction d) {
        blue.setDirection(d);
    }

    public void setYellowDirection(Direction d) {
        yellow.setDirection(d);
    }

    // Contrôles génériques hérités de Game
    @Override
    public void moveLeft() {
        setBlueDirection(Direction.LEFT);
    }

    @Override
    public void moveRight() {
        setBlueDirection(Direction.RIGHT);
    }

    @Override
    public void moveUp() {
        setBlueDirection(Direction.UP);
    }

    @Override
    public void moveDown() {
        setBlueDirection(Direction.DOWN);
    }

    // Appelé périodiquement par le Timer du Controller
    @Override
    public void tick() {
        step();
    }

    public void step() {
        if (gameOver || isPause()) {
            return;
        }

        tickCounter++;
        if (tickCounter < TICKS_PER_STEP) {
            return;
        }
        tickCounter = 0;

        aiYellow();

        advance(blue);
        advance(yellow);

        boolean blueDead = isDead(blue, yellow);
        boolean yellowDead = isDead(yellow, blue);

        if (blueDead || yellowDead) {
            // Un seul perdant par manche : le joueur en cas de collision simultanée
            Player loser = blueDead ? blue : yellow;
            loser.moto.loseLife();
            if (loser.moto.isalive()) {
                newRound();
            } else {
                loser.clearTrail();
                gameOver = true;
                endGame(blueDead ? "LOST" : "WIN");
            }
            return;
        }

        // Un point par case parcourue sans collision
        stepCounter++;
        if (stepCounter % STEPS_PER_POINT == 0) {
            addScore(1);
        }
    }

    private void advance(Player p) {
        p.applyPending();

        Entity seg = new Entity(p.trailIcon, p.cx - TRAIL / 2, p.cy - TRAIL / 2);
        if (observer != null) {
            seg.add(observer);
        }
        p.trail.add(seg);
        seg.notifyObserver();

        switch (p.dir) {
            case UP:
                p.cy -= STEP;
                break;
            case DOWN:
                p.cy += STEP;
                break;
            case LEFT:
                p.cx -= STEP;
                break;
            case RIGHT:
                p.cx += STEP;
                break;
        }
        p.place();
        p.moto.notifyObserver();
    }

    private boolean isDead(Player p, Player other) {
        boolean wall = p.cx - HALF < X0 || p.cx + HALF > X1
                || p.cy - HALF < Y0 || p.cy + HALF > Y1;
        boolean trail = p.hits(p.cx, p.cy) || other.hits(p.cx, p.cy);
        boolean headOn = p.cx == other.cx && p.cy == other.cy;
        return wall || trail || headOn;
    }

    // Après la perte d'une vie : traînées effacées et motos au départ
    private void newRound() {
        for (Player p : new Player[]{blue, yellow}) {
            p.clearTrail();
            p.moveToStart();
            p.moto.notifyObserver();
        }
        notifyObserver(); // Met à jour les vies affichées
    }

    private void aiYellow() {
        if (!isSafe(yellow, yellow.dir)) {
            for (Direction d : Direction.values()) {
                if (!isOpposite(yellow.dir, d) && isSafe(yellow, d)) {
                    yellow.setDirection(d);
                    return;
                }
            }
        }
    }

    private boolean isSafe(Player p, Direction d) {
        int nx = p.cx;
        int ny = p.cy;
        for (int i = 1; i <= LOOK; i++) {
            switch (d) {
                case UP:
                    ny -= STEP;
                    break;
                case DOWN:
                    ny += STEP;
                    break;
                case LEFT:
                    nx -= STEP;
                    break;
                case RIGHT:
                    nx += STEP;
                    break;
            }
            if (nx - HALF < X0 || nx + HALF > X1 || ny - HALF < Y0 || ny + HALF > Y1) {
                return false;
            }
            if (blue.hits(nx, ny) || yellow.hits(nx, ny)) {
                return false;
            }
        }
        return true;
    }

    private static ImageIcon rotate(Image img, int angle) {
        int w = img.getWidth(null);
        int h = img.getHeight(null);
        if (w <= 0 || h <= 0) {
            w = 30;
            h = 20;
        }
        int size = Math.max(w, h);
        BufferedImage bi = new BufferedImage(size, size, BufferedImage.TYPE_INT_ARGB);
        Graphics2D g2d = bi.createGraphics();
        g2d.rotate(Math.toRadians(angle), size / 2.0, size / 2.0);
        g2d.drawImage(img, (size - w) / 2, (size - h) / 2, null);
        g2d.dispose();
        return new ImageIcon(bi);
    }
}