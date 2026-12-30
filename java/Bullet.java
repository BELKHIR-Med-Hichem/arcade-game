// Bullet.java

public class Bullet extends Entity implements Runnable {

    private int minPositionY;
    private int maxPositionY;
    private int speed;
    private Game game;

    public Bullet(int speed, String imgPath, int x, int y, int minPositionY, int maxPositionY, Game game) {
        super(imgPath, x, y, 6, 16);
        this.speed = speed;
        this.minPositionY = minPositionY;
        this.maxPositionY = maxPositionY;
        this.game = game;
    }

    public Bullet(int speed, String imgPath, int x, int y, int maxPositionY) {
        this(speed, imgPath, x, y, 0, maxPositionY, null);
    }

    public int getSpeed() {
        return speed;
    }

    @Override
    public void move(int shiftX, int shiftY) {
        int newY = getY() + shiftY;
        if (newY >= minPositionY && newY <= maxPositionY) {
            super.move(shiftX, shiftY);
        }
    }

    @Override
    public void run() {
        while (isalive() && (game == null || game.isAlive())) {
            try {
                Thread.sleep(12);
                if (game == null || !game.isPause()) {
                    move(0, speed);
                }
            } catch (InterruptedException e) {
                Thread.currentThread().interrupt();
                break;
            }
        }
    }

    public boolean isOutOfZone() {
        int newY = getY() + speed;
        return newY < minPositionY || newY > maxPositionY;
    }
}