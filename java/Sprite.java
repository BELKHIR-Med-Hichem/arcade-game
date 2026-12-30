// Sprite.java

public class Sprite extends Entity {

    private int maxPositionX;
    private int speed = 10;

    public Sprite(String imgPath, int x, int y, int width, int height, int maxPositionX) {
        super(imgPath, x, y, width, height);
        this.maxPositionX = maxPositionX;
    }

    public Sprite(String imgPath, int x, int y, int maxPositionX) {
        this(imgPath, x, y, 42, 28, maxPositionX);
    }

    public void moveRight() {
        int nextX = Math.min(maxPositionX - sizeX() - 4, getX() + speed);
        move(nextX - getX(), 0);
    }

    public void moveLeft() {
        int nextX = Math.max(4, getX() - speed);
        move(nextX - getX(), 0);
    }
}