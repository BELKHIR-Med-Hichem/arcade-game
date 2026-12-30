# Generic Arcade Game

Three games in a single window: **Pong**, **Space Invaders** and **Tron**.
The project comes in two versions: Java/Swing for desktop, and C++/TouchGFX for the STM32H747I-DISCO board.

Built for the "Object-Oriented Approach" course (Master's degree, M2 Embedded Systems Engineering).

### Java version

| Pong | Space Invaders | Tron |
|---|---|---|
| ![Pong](rapport/java_pong.png) | ![Space Invaders](rapport/java_invaders.png) | ![Tron](rapport/java_tron.png) |

### STM32 version

| Menu | Pong | Space Invaders | Tron |
|---|---|---|---|
| ![Menu](rapport/ecran_menu.png) | ![Pong](rapport/ecran_pong.png) | ![Space Invaders](rapport/ecran_invaders.png) | ![Tron](rapport/ecran_tron.png) |

*STM32 screens come from the embedded C++ code, run on a computer with a simulated display.*

## Project structure

| Folder | Contents |
|---|---|
| `java/` | Java/Swing version |
| `stm32/` | C++ code of the embedded version |
| `rapport/` | Report in French (PDF), with UML diagrams |

## Running the Java version

You need a JDK. The `Sprites` folder must be inside `java/`.

```bash
cd java
javac -encoding UTF-8 *.java
java Main
```

Pick a game from the list, then click **Play**. The same button pauses and resumes the game.

| Game | Controls | Goal |
|---|---|---|
| Pong | Left and right arrows | Bounce the ball off the paddle 5 times |
| Space Invaders | Left and right arrows, space to shoot | Destroy all the enemies |
| Tron | Arrow keys | Make the other bike crash |

You have three lives in each game.

## STM32 version

The `stm32/` folder contains the user interface and the games (`gui/`), along with the TouchGFX Designer and STM32CubeMX configuration files. Drivers and generated files are not included, so this folder alone is not enough to build the firmware.

The games are played with the board's joystick and blue button.

## Design

- **MVC** architecture
- **Observer** pattern to update the display (Java version)
- **Factory Method** pattern to create the games
- **Adapter** pattern (`IRenderer` / `TouchGFXRenderer`) to draw on the board's screen

The design choices are explained in [the report](rapport/report_fr.pdf) (in French).
