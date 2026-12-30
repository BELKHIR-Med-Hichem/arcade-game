//Observable.java

import java.util.List;
import java.util.concurrent.CopyOnWriteArrayList;

public abstract class Observable {

    // Thread-safe : les threads du jeu notifient pendant que le contrôleur ajoute la vue
    private List<Observer> observers = new CopyOnWriteArrayList<>();

    public void add(Observer obs) {
        observers.add(obs);
    }

    public void notifyObserver() {
        for (Observer o : observers) {
            o.update(this);
        }
    }
}
