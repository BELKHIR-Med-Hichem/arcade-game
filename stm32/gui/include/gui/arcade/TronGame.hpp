// TronGame.hpp
#pragma once
#include "Game.hpp"
#include <array>
#include <cstring>

namespace arcade {

class TronGame final : public Game {
public:
    enum class Direction : uint8_t { UP = 0, DOWN = 1, LEFT = 2, RIGHT = 3 };

    static constexpr int16_t SCALE   = 2;
    static constexpr int16_t STEP    = 4;
    static constexpr int16_t TRAIL   = 4;
    static constexpr int16_t HALF    = 16;
    static constexpr int16_t LOOK    = 12;

    static constexpr int16_t X0      = 14;
    static constexpr int16_t Y0      = 46;
    static constexpr int16_t X1      = 462;
    static constexpr int16_t Y1      = 462;

    static constexpr int16_t GRID_W  = (X1 - X0) / STEP; // 112
    static constexpr int16_t GRID_H  = (Y1 - Y0) / STEP; // 104
    static constexpr uint32_t STEP_MS         = 30;
    static constexpr uint32_t RESPAWN_WAIT_MS = 700;
    static constexpr uint8_t ROUNDS_TO_WIN    = 3;

    TronGame() { reset(); }

    void reset() override {
        resetBase();
        roundsWon_ = 0U;
        resetArena(false);
    }

    void moveLeft()  override { setDirection(blue_, Direction::LEFT); }
    void moveRight() override { setDirection(blue_, Direction::RIGHT); }
    void moveUp()    override { setDirection(blue_, Direction::UP); }
    void moveDown()  override { setDirection(blue_, Direction::DOWN); }

    void update(uint32_t dt_ms) override {
        if (!alive_ || pause_) return;

        if (respawnPauseMs_ > 0U) {
            respawnPauseMs_ = (dt_ms >= respawnPauseMs_) ? 0U : (respawnPauseMs_ - dt_ms);
            return;
        }

        tickAcc_ += dt_ms;
        while (tickAcc_ >= STEP_MS && alive_ && respawnPauseMs_ == 0U) {
            tickAcc_ -= STEP_MS;
            step();
        }
    }

    void render(IRenderer& r) const override {
        r.fillRect(0, HUD_HEIGHT, PANEL_WIDTH, PANEL_HEIGHT - HUD_HEIGHT, Color565::BG_DARK);
        r.fillRect(X0, Y0, X1 - X0, Y1 - Y0, Color565::TRON_BG);

        // Grille cyan 32 px
        constexpr int16_t gridStep = 32;
        for (int16_t x = X0 + gridStep; x < X1; x += gridStep) {
            r.drawLine(x, Y0, x, Y1, Color565::CYAN_DIM);
        }
        for (int16_t y = Y0 + gridStep; y < Y1; y += gridStep) {
            r.drawLine(X0, y, X1, y, Color565::CYAN_DIM);
        }

        // Bordure lumineuse
        r.drawRect(X0, Y0, X1 - X0, Y1 - Y0, Color565::CYAN);

        // Traînées depuis la grille compacte
        for (int16_t gy = 0; gy < GRID_H; ++gy) {
            for (int16_t gx = 0; gx < GRID_W; ++gx) {
                const uint8_t cell = getCellGrid(gx, gy);
                if (cell != 0U) {
                    const uint16_t col = (cell == 1U) ? Color565::CYAN : Color565::YELLOW;
                    const int16_t px = static_cast<int16_t>(X0 + gx * STEP - TRAIL / 2);
                    const int16_t py = static_cast<int16_t>(Y0 + gy * STEP - TRAIL / 2);
                    r.fillRect(px, py, TRAIL, TRAIL, col);
                }
            }
        }

        // Motos
        drawBike(r, blue_);
        drawBike(r, yellow_);
    }

private:
    struct Player {
        int16_t cx;
        int16_t cy;
        Direction dir;
        Direction pending;
        bool hasPending;
        bool alive;
        uint8_t trailId;
    };

    void resetArena(bool withDelay) {
        trailGrid_.fill(0U);
        tickAcc_ = 0U;
        stepCount_ = 0U;
        respawnPauseMs_ = withDelay ? RESPAWN_WAIT_MS : 0U;

        blue_   = { X0 + 100, Y0 + 140, Direction::RIGHT, Direction::RIGHT, false, true, 1 };
        yellow_ = { X0 + 348, Y0 + 276, Direction::LEFT,  Direction::LEFT,  false, true, 2 };
    }

    static bool isOpposite(Direction a, Direction b) {
        return (a == Direction::UP    && b == Direction::DOWN) ||
               (a == Direction::DOWN  && b == Direction::UP)   ||
               (a == Direction::LEFT  && b == Direction::RIGHT)||
               (a == Direction::RIGHT && b == Direction::LEFT);
    }

    static void setDirection(Player& p, Direction d) {
        if (!isOpposite(p.dir, d)) {
            p.pending = d;
            p.hasPending = true;
        }
    }

    uint8_t getCellGrid(int16_t gx, int16_t gy) const {
        if (gx < 0 || gx >= GRID_W || gy < 0 || gy >= GRID_H) return 0U;
        const uint32_t idx = static_cast<uint32_t>(gy * GRID_W + gx);
        return static_cast<uint8_t>((trailGrid_[idx >> 2] >> ((idx & 3U) << 1)) & 0x03U);
    }

    void setCellWorld(int16_t x, int16_t y, uint8_t val) {
        const int16_t gx = static_cast<int16_t>((x - X0) / STEP);
        const int16_t gy = static_cast<int16_t>((y - Y0) / STEP);
        if (gx < 0 || gx >= GRID_W || gy < 0 || gy >= GRID_H) return;
        const uint32_t idx = static_cast<uint32_t>(gy * GRID_W + gx);
        const uint32_t shift = (idx & 3U) << 1;
        trailGrid_[idx >> 2] = static_cast<uint8_t>(
            (trailGrid_[idx >> 2] & ~(0x03U << shift)) | ((val & 0x03U) << shift));
    }

    bool hitsTrail(int16_t x, int16_t y) const {
        const int16_t gx = static_cast<int16_t>((x - X0) / STEP);
        const int16_t gy = static_cast<int16_t>((y - Y0) / STEP);
        return getCellGrid(gx, gy) != 0U;
    }

    void step() {
        aiYellow();
        advance(blue_);
        advance(yellow_);

        const bool blueDead   = isDead(blue_, yellow_);
        const bool yellowDead = isDead(yellow_, blue_);

        if (blueDead) {
            if (loseLife()) {
                resetArena(true);
            } else {
                blue_.alive = false;
                endGame(GameStatus::LOST);
            }
        } else if (yellowDead) {
            addScore(100U);
            ++roundsWon_;
            if (roundsWon_ >= ROUNDS_TO_WIN) {
                yellow_.alive = false;
                endGame(GameStatus::WIN);
            } else {
                resetArena(true);
            }
        } else {
            ++stepCount_;
            if (stepCount_ >= 15U) {
                stepCount_ = 0U;
                addScore(10U);
            }
        }
    }

    void advance(Player& p) {
        if (p.hasPending) {
            p.dir = p.pending;
            p.hasPending = false;
        }
        setCellWorld(p.cx, p.cy, p.trailId);

        switch (p.dir) {
            case Direction::UP:    p.cy = static_cast<int16_t>(p.cy - STEP); break;
            case Direction::DOWN:  p.cy = static_cast<int16_t>(p.cy + STEP); break;
            case Direction::LEFT:  p.cx = static_cast<int16_t>(p.cx - STEP); break;
            case Direction::RIGHT: p.cx = static_cast<int16_t>(p.cx + STEP); break;
        }
    }

    bool isDead(const Player& p, const Player& other) const {
        const bool wall = (p.cx - HALF < X0) || (p.cx + HALF > X1) ||
                          (p.cy - HALF < Y0) || (p.cy + HALF > Y1);
        const bool trail = hitsTrail(p.cx, p.cy);
        const bool headOn = (p.cx == other.cx) && (p.cy == other.cy);
        return wall || trail || headOn;
    }

    void aiYellow() {
        if (!isSafe(yellow_, yellow_.dir)) {
            constexpr std::array<Direction, 4> dirs = {
                Direction::UP, Direction::DOWN, Direction::LEFT, Direction::RIGHT
            };
            for (Direction d : dirs) {
                if (!isOpposite(yellow_.dir, d) && isSafe(yellow_, d)) {
                    setDirection(yellow_, d);
                    return;
                }
            }
        }
    }

    bool isSafe(const Player& p, Direction d) const {
        int16_t nx = p.cx;
        int16_t ny = p.cy;
        for (int16_t i = 1; i <= LOOK; ++i) {
            switch (d) {
                case Direction::UP:    ny = static_cast<int16_t>(ny - STEP); break;
                case Direction::DOWN:  ny = static_cast<int16_t>(ny + STEP); break;
                case Direction::LEFT:  nx = static_cast<int16_t>(nx - STEP); break;
                case Direction::RIGHT: nx = static_cast<int16_t>(nx + STEP); break;
            }
            if (nx - HALF < X0 || nx + HALF > X1 || ny - HALF < Y0 || ny + HALF > Y1) {
                return false;
            }
            if (hitsTrail(nx, ny)) {
                return false;
            }
        }
        return true;
    }

    static void drawBike(IRenderer& r, const Player& p) {
        if (!p.alive) return;
        const bool horiz = (p.dir == Direction::LEFT || p.dir == Direction::RIGHT);
        const int16_t w = horiz ? 30 : 20;
        const int16_t h = horiz ? 20 : 30;

        SpriteId sprite = SpriteId::BIKE_BLUE_RIGHT;
        if (p.trailId == 1U) {
            switch (p.dir) {
                case Direction::UP:    sprite = SpriteId::BIKE_BLUE_UP;    break;
                case Direction::DOWN:  sprite = SpriteId::BIKE_BLUE_DOWN;  break;
                case Direction::LEFT:  sprite = SpriteId::BIKE_BLUE_LEFT;  break;
                case Direction::RIGHT: sprite = SpriteId::BIKE_BLUE_RIGHT; break;
            }
        } else {
            switch (p.dir) {
                case Direction::UP:    sprite = SpriteId::BIKE_YELLOW_UP;    break;
                case Direction::DOWN:  sprite = SpriteId::BIKE_YELLOW_DOWN;  break;
                case Direction::LEFT:  sprite = SpriteId::BIKE_YELLOW_LEFT;  break;
                case Direction::RIGHT: sprite = SpriteId::BIKE_YELLOW_RIGHT; break;
            }
        }

        r.drawSprite(sprite,
                     static_cast<int16_t>(p.cx - w / 2),
                     static_cast<int16_t>(p.cy - h / 2),
                     w, h);
    }

    Player blue_{};
    Player yellow_{};
    uint32_t tickAcc_ = 0U;
    uint32_t respawnPauseMs_ = 0U;
    uint8_t stepCount_ = 0U;
    uint8_t roundsWon_ = 0U;
    std::array<uint8_t, (GRID_W * GRID_H) / 4> trailGrid_{};
};

} // namespace arcade