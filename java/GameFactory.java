
public class GameFactory {

    public static Game createGame(TypeGame type, View view) {
        Game game = null;
        switch (type) {
            case PONG:
                game = new Pong(view);
                break;
            case SPACEINVADERS:
                game = new SpaceInvaders(view);
                break;
            case TRON:
                game = new Tron(view);
                break;
        }
        return game;
    }

    public static Game createGame() {
        return null;
    }
}
