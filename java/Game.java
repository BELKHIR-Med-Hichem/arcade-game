public abstract class Game extends Observable {
    protected volatile boolean alive = true;
    private volatile boolean pause = false;
    protected String status = "PLAY"; // "PLAY", "WIN" ou "LOST"
    private volatile int score = 0;

    public boolean isAlive() { return alive; }
    public boolean isPause() { return pause; }
    public void togglePlayPause() { pause = !pause; }
    public String getStatus() { return status; }
    public int getScore() { return score; }

    // Vies restantes du joueur, affichées par la View
    public abstract int getLives();

    // Ajoute des points et prévient la View pour rafraîchir l'affichage du score
    protected void addScore(int points) {
        score += points;
        notifyObserver();
    }

    // Méthode appelée dès qu'un jeu est gagné ou perdu
    protected void endGame(String endStatus) {
        this.status = endStatus;
        this.alive = false;
        notifyObserver(); // Prévient la View que la partie est finie
    }

    public abstract void moveLeft();
    public abstract void moveRight();
    public void moveUp() {}
    public void moveDown() {}
    public void launchPlayerBullet() {}

    // Appelée à chaque tick du Timer du Controller (vide pour les jeux qui ont leurs propres threads)
    public void tick() {}
}