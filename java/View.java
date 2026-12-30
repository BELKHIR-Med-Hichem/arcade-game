// View.java

import java.awt.BasicStroke;
import java.awt.Color;
import java.awt.Component;
import java.awt.Dimension;
import java.awt.Font;
import java.awt.Graphics;
import java.awt.Graphics2D;
import java.awt.Image;
import java.awt.Insets;
import java.awt.RenderingHints;
import java.awt.event.ComponentAdapter;
import java.awt.event.ComponentEvent;
import java.util.Hashtable;
import javax.swing.*;

public class View implements Observer {

    // Dimensions LOGIQUES du jeu : les modèles raisonnent toujours dans ce repère,
    // quelle que soit la taille réelle de la fenêtre.
    public static final int PANEL_WIDTH = 480;
    public static final int PANEL_HEIGHT = 520;
    public static final int HUD_HEIGHT = 34;

    private JFrame frame = new JFrame("Arcade Game");
    private JPanel root = new JPanel(null);      // occupe toute la fenêtre
    private GamePanel panel = new GamePanel();   // zone de jeu, centrée dans root
    private double scale = 1.0;                  // pixels écran par unité logique
    private Hashtable<Entity, JLabel> table = new Hashtable<Entity, JLabel>();

    private JButton button = new JButton("Play");
    private String[] strcomboBox = {"Pong", "SpaceInvaders", "Tron"};
    private JComboBox<String> comboBox = new JComboBox<String>(strcomboBox);
    private JLabel statusLabel = new JLabel("", SwingConstants.CENTER);
    private JLabel scoreLabel = new JLabel("Score : 0");
    private JLabel livesLabel = new JLabel("", SwingConstants.RIGHT);

    private String currentGame = "PONG";
    private Image tronBoardImage;

    public View() {
        tronBoardImage = loadImage("Sprites/Tron/board.png");

        panel.setLayout(null);
        root.setBackground(Color.BLACK);
        root.setPreferredSize(new Dimension(PANEL_WIDTH, PANEL_HEIGHT));
        root.add(panel);

        comboBox.setFocusable(false);
        comboBox.addActionListener(e -> {
            currentGame = getTypeGame().toUpperCase();
            panel.repaint();
        });
        panel.add(comboBox);

        button.setFocusable(false);
        button.setMargin(new Insets(0, 0, 0, 0));
        panel.add(button);

        scoreLabel.setForeground(Color.WHITE);
        panel.add(scoreLabel);
        livesLabel.setForeground(Color.WHITE);
        panel.add(livesLabel);

        statusLabel.setOpaque(true);
        statusLabel.setBackground(new Color(0, 0, 0, 190));
        statusLabel.setVisible(false);
        panel.add(statusLabel);

        // À chaque redimensionnement, on recalcule l'échelle et on replace tout
        root.addComponentListener(new ComponentAdapter() {
            @Override
            public void componentResized(ComponentEvent e) {
                resizeGame();
            }
        });

        frame.setContentPane(root);
        frame.pack();
        resizeGame();
        frame.setMinimumSize(new Dimension(360, 420));
        frame.setLocationRelativeTo(null);
        frame.setDefaultCloseOperation(JFrame.EXIT_ON_CLOSE);
        frame.setVisible(true);
    }

    // Agrandit la zone de jeu au maximum en gardant ses proportions, puis la centre
    private void resizeGame() {
        int w = root.getWidth();
        int h = root.getHeight();
        if (w <= 0 || h <= 0) {
            return;
        }
        scale = Math.min((double) w / PANEL_WIDTH, (double) h / PANEL_HEIGHT);
        int gameW = toScreen(PANEL_WIDTH);
        int gameH = toScreen(PANEL_HEIGHT);
        panel.setBounds((w - gameW) / 2, (h - gameH) / 2, gameW, gameH);

        place(scoreLabel, 10, 5, 100, 24);
        place(comboBox, 115, 5, 150, 24);
        place(button, 275, 5, 90, 24);
        place(livesLabel, 370, 5, 100, 24);
        place(statusLabel, 90, 220, 300, 60);
        scoreLabel.setFont(scaledFont(14));
        livesLabel.setFont(scaledFont(14));
        comboBox.setFont(scaledFont(12));
        button.setFont(scaledFont(12));
        statusLabel.setFont(scaledFont(32));

        for (Entity entity : table.keySet()) {
            placeEntity(entity, table.get(entity));
        }
        root.repaint();
    }

    // Conversion coordonnée logique -> pixels écran
    private int toScreen(int logical) {
        return (int) Math.round(logical * scale);
    }

    private Font scaledFont(int size) {
        return new Font("Arial", Font.BOLD, 1).deriveFont((float) (size * scale));
    }

    // On convertit les deux bords (et non la largeur) pour que deux éléments
    // voisins restent jointifs après l'arrondi (traînées de Tron)
    private void place(Component c, int x, int y, int width, int height) {
        int left = toScreen(x);
        int top = toScreen(y);
        c.setBounds(left, top, toScreen(x + width) - left, toScreen(y + height) - top);
    }

    private void placeEntity(Entity entity, JLabel label) {
        place(label, entity.getX(), entity.getY(), entity.sizeX(), entity.sizeY());
    }

    private Image loadImage(String imgPath) {
        ImageIcon icon;
        if (getClass().getResource(imgPath) != null) {
            icon = new ImageIcon(getClass().getResource(imgPath));
        } else if (getClass().getResource("/" + imgPath) != null) {
            icon = new ImageIcon(getClass().getResource("/" + imgPath));
        } else {
            icon = new ImageIcon(imgPath);
        }
        return (icon.getIconWidth() > 0 && icon.getIconHeight() > 0) ? icon.getImage() : null;
    }

    // JLabel dont l'image s'étire à la taille du composant
    private static class EntityLabel extends JLabel {

        @Override
        protected void paintComponent(Graphics g) {
            Graphics2D g2 = (Graphics2D) g.create();
            g2.setRenderingHint(RenderingHints.KEY_INTERPOLATION, RenderingHints.VALUE_INTERPOLATION_BILINEAR);
            g2.drawImage(((ImageIcon) getIcon()).getImage(), 0, 0, getWidth(), getHeight(), null);
            g2.dispose();
        }
    }

    private class GamePanel extends JPanel {

        @Override
        protected void paintComponent(Graphics g) {
            super.paintComponent(g);
            Graphics2D g2 = (Graphics2D) g.create();
            g2.setRenderingHint(RenderingHints.KEY_ANTIALIASING, RenderingHints.VALUE_ANTIALIAS_ON);
            g2.scale(scale, scale); // tout le décor est dessiné en coordonnées logiques

            // Fond général sombre
            g2.setColor(new Color(14, 18, 30));
            g2.fillRect(0, 0, PANEL_WIDTH, PANEL_HEIGHT);

            if ("TRON".equals(currentGame)) {
                drawTronArena(g2);
            } else if ("PONG".equals(currentGame)) {
                drawPongArena(g2);
            } else if ("SPACEINVADERS".equals(currentGame)) {
                drawSpaceArena(g2);
            }

            // Barre supérieure (HUD)
            g2.setColor(new Color(22, 27, 42));
            g2.fillRect(0, 0, PANEL_WIDTH, HUD_HEIGHT);
            g2.setColor(new Color(70, 90, 130));
            g2.drawLine(0, HUD_HEIGHT, PANEL_WIDTH, HUD_HEIGHT);

            g2.dispose();
        }

        private void drawTronArena(Graphics2D g2) {
            if (tronBoardImage != null) {
                int bw = tronBoardImage.getWidth(null) * Tron.SCALE;
                int bh = tronBoardImage.getHeight(null) * Tron.SCALE;
                g2.drawImage(tronBoardImage, 0, 0, bw, bh, null);
            } else {
                g2.setColor(new Color(6, 12, 24));
                g2.fillRect(Tron.X0, Tron.Y0, Tron.X1 - Tron.X0, Tron.Y1 - Tron.Y0);
            }

            // Grille néon cyan alignée sur l'arène (448 x 416 = 14 x 13 cases de 32 px)
            int gridStep = 32;
            g2.setColor(new Color(0, 180, 255, 55));
            for (int x = Tron.X0 + gridStep; x < Tron.X1; x += gridStep) {
                g2.drawLine(x, Tron.Y0, x, Tron.Y1);
            }
            for (int y = Tron.Y0 + gridStep; y < Tron.Y1; y += gridStep) {
                g2.drawLine(Tron.X0, y, Tron.X1, y);
            }

            // Bordure lumineuse de la zone de jeu
            g2.setColor(new Color(0, 220, 255));
            g2.setStroke(new BasicStroke(2f));
            g2.drawRect(Tron.X0, Tron.Y0, Tron.X1 - Tron.X0, Tron.Y1 - Tron.Y0);
        }

        private void drawPongArena(Graphics2D g2) {
            g2.setColor(new Color(20, 25, 38));
            g2.fillRect(0, HUD_HEIGHT, PANEL_WIDTH, PANEL_HEIGHT - HUD_HEIGHT);

            // Ligne médiane en pointillés
            g2.setColor(new Color(255, 255, 255, 60));
            float[] dash = {10f, 10f};
            g2.setStroke(new BasicStroke(2f, BasicStroke.CAP_BUTT, BasicStroke.JOIN_MITER, 10f, dash, 0f));
            int midY = HUD_HEIGHT + (PANEL_HEIGHT - HUD_HEIGHT) / 2;
            g2.drawLine(10, midY, PANEL_WIDTH - 10, midY);

            // Cadre du terrain
            g2.setStroke(new BasicStroke(2f));
            g2.setColor(new Color(120, 160, 220, 140));
            g2.drawRect(1, HUD_HEIGHT + 1, PANEL_WIDTH - 3, PANEL_HEIGHT - HUD_HEIGHT - 3);
        }

        private void drawSpaceArena(Graphics2D g2) {
            g2.setColor(new Color(10, 12, 24));
            g2.fillRect(0, HUD_HEIGHT, PANEL_WIDTH, PANEL_HEIGHT - HUD_HEIGHT);

            // Étoiles fixes en arrière-plan
            g2.setColor(new Color(200, 220, 255, 110));
            for (int i = 0; i < 45; i++) {
                int sx = (i * 97 + 23) % (PANEL_WIDTH - 10) + 5;
                int sy = HUD_HEIGHT + 10 + (i * 61 + 17) % (PANEL_HEIGHT - HUD_HEIGHT - 60);
                int size = (i % 3 == 0) ? 2 : 1;
                g2.fillRect(sx, sy, size, size);
            }

            // Ligne de défense au-dessus du vaisseau
            g2.setColor(new Color(0, 220, 130, 90));
            g2.drawLine(10, 460, PANEL_WIDTH - 10, 460);
        }
    }

    // Réinitialise l'affichage lors du lancement d'une nouvelle partie
    public void resetView() {
        currentGame = getTypeGame().toUpperCase();
        for (JLabel label : table.values()) {
            panel.remove(label);
        }
        table.clear();
        statusLabel.setVisible(false);
        scoreLabel.setText("Score : 0");
        comboBox.setEnabled(false); // pas de changement de jeu pendant une partie
        panel.revalidate();
        panel.repaint();
        frame.requestFocusInWindow();
    }

    @Override
    public void update(Observable obs) {
        SwingUtilities.invokeLater(() -> {
            if (obs instanceof Entity) {
                Entity entity = (Entity) obs;
                JLabel jlabel = table.get(entity);

                if (!entity.isalive() && jlabel != null) {
                    panel.remove(jlabel);
                    table.remove(entity);
                    panel.revalidate();
                } else if (entity.isalive() && jlabel == null) {
                    jlabel = new EntityLabel();
                    jlabel.setIcon(entity.getimage());
                    table.put(entity, jlabel);
                    panel.add(jlabel);
                    placeEntity(entity, jlabel);
                    panel.revalidate();
                } else if (entity.isalive() && jlabel != null) {
                    if (jlabel.getIcon() != entity.getimage()) {
                        jlabel.setIcon(entity.getimage());
                    }
                    placeEntity(entity, jlabel);
                }
            } else if (obs instanceof Game) {
                Game game = (Game) obs;
                scoreLabel.setText("Score : " + game.getScore());
                livesLabel.setText("Vies : " + game.getLives());
                if (game.getStatus().equals("WIN")) {
                    statusLabel.setText("YOU WIN !");
                    statusLabel.setForeground(new Color(60, 230, 120));
                    statusLabel.setVisible(true);
                    panel.setComponentZOrder(statusLabel, 0);
                    button.setText("Play");
                    comboBox.setEnabled(true);
                } else if (game.getStatus().equals("LOST")) {
                    statusLabel.setText("YOU LOST !");
                    statusLabel.setForeground(new Color(255, 75, 75));
                    statusLabel.setVisible(true);
                    panel.setComponentZOrder(statusLabel, 0);
                    button.setText("Play");
                    comboBox.setEnabled(true);
                }
            }
            panel.repaint();
        });
    }

    public void addListeners(Controller controller) {
        frame.addKeyListener(controller);
        button.addActionListener(controller);
    }

    public String getTypeGame() {
        return (String) comboBox.getSelectedItem();
    }

    public JButton getButton() {
        return button;
    }
}