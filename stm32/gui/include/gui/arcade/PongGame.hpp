// PongGame.hpp
#pragma once
#include "Entity.hpp"
#include "Game.hpp"
#include <algorithm>
#include <cstdlib>

namespace arcade {

class PongGame final : public Game {
public:
    static constexpr int16_t TOP_LIMIT        = HUD_HEIGHT + 2;
    static constexpr int16_t BALL_SIZE        = 14;
    static constexpr int16_t PADDLE_W         = 90;
    static constexpr int16_t PADDLE_H         = 14;
    static constexpr int16_t PADDLE_Y         = PANEL_HEIGHT - 40;
    static constexpr int16_t PADDLE_SPEED     = 20;
    static constexpr uint32_t TICK_MS         = 10;
    static constexpr uint32_t RESPAWN_WAIT_MS = 600;

    PongGame() { reset(); }

    void reset() override {
        resetBase();
        bounces_ = 0U;
        resetRound(false);
    }

    void moveRight() override {
        const int16_t limit = static_cast<int16_t>(PANEL_WIDTH - paddle_.sizeX() - 4);
        const int16_t nextX = std::min<int16_t>(limit, static_cast<int16_t>(paddle_.getX() + PADDLE_SPEED));
        paddle_.setX(nextX);
    }

    void moveLeft() override {
        const int16_t nextX = std::max<int16_t>(4, static_cast<int16_t>(paddle_.getX() - PADDLE_SPEED));
        paddle_.setX(nextX);
    }

    void update(uint32_t dt_ms) override {
        if (!alive_ || pause_) return;

        if (respawnPauseMs_ > 0U) {
            respawnPauseMs_ = (dt_ms >= respawnPauseMs_) ? 0U : (respawnPauseMs_ - dt_ms);
            return;
        }

        tickAcc_ += dt_ms;
        while (tickAcc_ >= TICK_MS && alive_ && respawnPauseMs_ == 0U) {
            tickAcc_ -= TICK_MS;
            moveBall();
        }
    }

    void render(IRenderer& r) const override {
        r.fillRect(0, HUD_HEIGHT, PANEL_WIDTH, PANEL_HEIGHT - HUD_HEIGHT, Color565::PONG_BG);

        // Ligne médiane en pointillés
        const int16_t midY = HUD_HEIGHT + (PANEL_HEIGHT - HUD_HEIGHT) / 2;
        for (int16_t x = 10; x < PANEL_WIDTH - 10; x += 20) {
            r.drawLine(x, midY, static_cast<int16_t>(std::min<int>(x + 10, PANEL_WIDTH - 10)), midY, Color565::HUD_BORDER);
        }

        // Cadre du terrain
        r.drawRect(1, HUD_HEIGHT + 1, PANEL_WIDTH - 3, PANEL_HEIGHT - HUD_HEIGHT - 3, Color565::HUD_BORDER);

        // Raquette et balle
        if (paddle_.isAlive()) {
            r.fillRect(paddle_.getX(), paddle_.getY(), paddle_.sizeX(), paddle_.sizeY(), Color565::LIGHT_BLUE);
        }
        if (ball_.isAlive()) {
            const int16_t radius = BALL_SIZE / 2;
            const uint16_t ballCol = (respawnPauseMs_ > 0U) ? Color565::YELLOW : Color565::WHITE;
            r.fillCircle(static_cast<int16_t>(ball_.getX() + radius),
                         static_cast<int16_t>(ball_.getY() + radius),
                         radius, ballCol);
        }
    }

private:
    void resetRound(bool withDelay) {
        ball_.reset((PANEL_WIDTH - BALL_SIZE) / 2, TOP_LIMIT + 40, BALL_SIZE, BALL_SIZE);
        paddle_.reset((PANEL_WIDTH - PADDLE_W) / 2, PADDLE_Y, PADDLE_W, PADDLE_H);
        speedX_ = 3;
        speedY_ = 3;
        tickAcc_ = 0U;
        respawnPauseMs_ = withDelay ? RESPAWN_WAIT_MS : 0U;
    }

    void moveBall() {
        ball_.move(speedX_, speedY_);

        if (ball_.getX() <= 2) {
            ball_.setX(2);
            speedX_ = static_cast<int16_t>(std::abs(speedX_));
        } else if (ball_.getX() + ball_.sizeX() >= PANEL_WIDTH - 2) {
            ball_.setX(static_cast<int16_t>(PANEL_WIDTH - 2 - ball_.sizeX()));
            speedX_ = static_cast<int16_t>(-std::abs(speedX_));
        }

        if (ball_.getY() <= TOP_LIMIT) {
            ball_.setY(TOP_LIMIT);
            speedY_ = static_cast<int16_t>(std::abs(speedY_));
        }

        if (speedY_ > 0 && ball_.collides(paddle_)) {
            ball_.setY(static_cast<int16_t>(paddle_.getY() - ball_.sizeY()));
            speedY_ = static_cast<int16_t>(-std::abs(speedY_));

            const int16_t ballCenter   = static_cast<int16_t>(ball_.getX() + ball_.sizeX() / 2);
            const int16_t paddleCenter = static_cast<int16_t>(paddle_.getX() + paddle_.sizeX() / 2);
            int16_t offset = static_cast<int16_t>((ballCenter - paddleCenter) / 10);
            if (offset == 0) {
                offset = (speedX_ >= 0) ? 2 : -2;
            }
            speedX_ = std::max<int16_t>(-5, std::min<int16_t>(5, offset));

            addScore(100U);
            ++bounces_;
            if (bounces_ >= 5U) {
                endGame(GameStatus::WIN);
                return;
            }
        }

        if (ball_.getY() > PANEL_HEIGHT) {
            if (loseLife()) {
                resetRound(true);
            } else {
                ball_.kill();
                endGame(GameStatus::LOST);
            }
        }
    }

    Entity ball_;
    Entity paddle_;
    int16_t speedX_ = 3;
    int16_t speedY_ = 3;
    uint8_t bounces_ = 0U;
    uint32_t tickAcc_ = 0U;
    uint32_t respawnPauseMs_ = 0U;
};

} // namespace arcade