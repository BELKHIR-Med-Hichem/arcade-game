// ArcadeConfig.hpp
#pragma once
#include <cstdint>

namespace arcade {

constexpr int16_t PANEL_WIDTH  = 480;
constexpr int16_t PANEL_HEIGHT = 480;
constexpr int16_t HUD_HEIGHT   = 34;

enum class TypeGame : uint8_t {
    PONG = 0,
    SPACEINVADERS = 1,
    TRON = 2
};

enum class GameStatus : uint8_t {
    PLAY = 0,
    WIN  = 1,
    LOST = 2
};

enum class InputAction : uint8_t {
    LEFT,
    RIGHT,
    UP,
    DOWN,
    FIRE,
    CONFIRM,
    PLAY_PAUSE,
    MENU,
    NEXT_GAME
};

enum class SpriteId : uint8_t {
    SHIP_PLAYER = 0,
    ALIEN,
    BIKE_BLUE_UP,
    BIKE_BLUE_DOWN,
    BIKE_BLUE_LEFT,
    BIKE_BLUE_RIGHT,
    BIKE_YELLOW_UP,
    BIKE_YELLOW_DOWN,
    BIKE_YELLOW_LEFT,
    BIKE_YELLOW_RIGHT
};

namespace Color565 {
    constexpr uint16_t BG_DARK      = 0x0883; // (14, 18, 30)
    constexpr uint16_t HUD_BG       = 0x10E5; // (22, 27, 42)
    constexpr uint16_t HUD_BORDER   = 0x42D0; // (70, 90, 130)
    constexpr uint16_t WHITE        = 0xFFFF;
    constexpr uint16_t LIGHT_BLUE   = 0x8EDF; // (140, 220, 255)
    constexpr uint16_t CYAN         = 0x07FF;
    constexpr uint16_t CYAN_DIM     = 0x02D0;
    constexpr uint16_t YELLOW       = 0xFFE0;
    constexpr uint16_t GREEN_WIN    = 0x3F2F; // (60, 230, 120)
    constexpr uint16_t RED_LOST     = 0xFA49; // (255, 75, 75)
    constexpr uint16_t PONG_BG      = 0x10C4; // (20, 25, 38)
    constexpr uint16_t SPACE_BG     = 0x0863; // (10, 12, 24)
    constexpr uint16_t TRON_BG      = 0x0063; // (6, 12, 24)
    constexpr uint16_t DEFENSE_LINE = 0x06D0; // (0, 220, 130)
    constexpr uint16_t ALIEN_COLOR  = 0xF81F;
    constexpr uint16_t SHIP_COLOR   = 0x07E0;
}

} // namespace arcade