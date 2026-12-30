// SpaceInvadersGame.hpp
#pragma once
#include "Entity.hpp"
#include "Game.hpp"
#include <array>

namespace arcade {

class SpaceInvadersGame final : public Game {
public:
    static constexpr int16_t TOP_LIMIT        = HUD_HEIGHT + 4;
    static constexpr int16_t PLAYER_W         = 42;
    static constexpr int16_t PLAYER_H         = 28;
    static constexpr int16_t PLAYER_Y         = PANEL_HEIGHT - 48;
    static constexpr int16_t BULLET_MAX_Y     = PANEL_HEIGHT - 20;
    static constexpr uint32_t FIRE_COOLDOWN   = 250;
    static constexpr uint32_t INVULN_DURATION = 1200;
    static constexpr uint8_t MAX_ENEMY_SHOTS  = 4;

    static constexpr uint8_t ENEMY_ROWS       = 3;
    static constexpr uint8_t ENEMY_COLS       = 6;
    static constexpr uint8_t ENEMY_COUNT      = ENEMY_ROWS * ENEMY_COLS;
    static constexpr uint8_t BULLET_POOL_SIZE = 16;

    static constexpr uint32_t BULLET_TICK_MS  = 12;
    static constexpr uint32_t LOGIC_TICK_MS   = 15;
    static constexpr uint32_t ENEMY_TICK_MS   = 30;

    SpaceInvadersGame() { reset(); }

    void reset() override {
        resetBase();
        player_.init((PANEL_WIDTH - PLAYER_W) / 2, PLAYER_Y, PLAYER_W, PLAYER_H, PANEL_WIDTH, 10);

        constexpr int16_t startX = 48;
        constexpr int16_t startY = HUD_HEIGHT + 20;
        constexpr int16_t spacingX = 64;
        constexpr int16_t spacingY = 38;
        uint8_t idx = 0;
        for (uint8_t row = 0; row < ENEMY_ROWS; ++row) {
            for (uint8_t col = 0; col < ENEMY_COLS; ++col) {
                enemies_[idx++].reset(
                    static_cast<int16_t>(startX + col * spacingX),
                    static_cast<int16_t>(startY + row * spacingY),
                    32, 24);
            }
        }

        for (auto& b : bullets_) {
            b.kill();
        }

        enemySpeed_ = 2;
        enemyDir_   = 1;
        wallHits_   = 0U;

        elapsedMs_  = FIRE_COOLDOWN;
        lastShotMs_ = 0U;
        invulnMs_   = 0U;
        bulletAcc_  = 0U;
        enemyAcc_   = 0U;
        logicAcc_   = 0U;
    }

    void seedRng(uint32_t seed) { rngState_ = (seed != 0U) ? seed : 0x12345678U; }

    void moveLeft() override {
        if (player_.isAlive()) player_.moveLeft();
    }

    void moveRight() override {
        if (player_.isAlive()) player_.moveRight();
    }

    void launchPlayerBullet() override {
        if (!alive_ || pause_ || !player_.isAlive()) return;
        if (elapsedMs_ - lastShotMs_ >= FIRE_COOLDOWN) {
            lastShotMs_ = elapsedMs_;
            const int16_t bx = static_cast<int16_t>(player_.getX() + (player_.sizeX() - Bullet::WIDTH) / 2);
            const int16_t by = static_cast<int16_t>(player_.getY() - Bullet::HEIGHT);
            spawnBullet(bx, by, -7);
        }
    }

    void update(uint32_t dt_ms) override {
        if (!alive_ || pause_) return;
        elapsedMs_ += dt_ms;

        if (invulnMs_ > 0U) {
            invulnMs_ = (dt_ms >= invulnMs_) ? 0U : (invulnMs_ - dt_ms);
        }

        bulletAcc_ += dt_ms;
        while (bulletAcc_ >= BULLET_TICK_MS) {
            bulletAcc_ -= BULLET_TICK_MS;
            for (auto& b : bullets_) {
                if (b.isAlive()) b.step();
            }
        }

        enemyAcc_ += dt_ms;
        while (enemyAcc_ >= ENEMY_TICK_MS) {
            enemyAcc_ -= ENEMY_TICK_MS;
            moveEnemies();
        }

        logicAcc_ += dt_ms;
        while (logicAcc_ >= LOGIC_TICK_MS && alive_) {
            logicAcc_ -= LOGIC_TICK_MS;
            launchEnemyBullet();
            handleCollisions();
            checkEndConditions();
        }
    }

    void render(IRenderer& r) const override {
        r.fillRect(0, HUD_HEIGHT, PANEL_WIDTH, PANEL_HEIGHT - HUD_HEIGHT, Color565::SPACE_BG);

        // Étoiles déterministes
        for (int i = 0; i < 45; ++i) {
            const int16_t sx = static_cast<int16_t>((i * 97 + 23) % (PANEL_WIDTH - 10) + 5);
            const int16_t sy = static_cast<int16_t>(HUD_HEIGHT + 10 + (i * 61 + 17) % (PANEL_HEIGHT - HUD_HEIGHT - 60));
            const int16_t sz = (i % 3 == 0) ? 2 : 1;
            r.fillRect(sx, sy, sz, sz, Color565::LIGHT_BLUE);
        }

        // Ligne de défense
        const int16_t defenseY = static_cast<int16_t>(PANEL_HEIGHT - 60);
        r.drawLine(10, defenseY, PANEL_WIDTH - 10, defenseY, Color565::DEFENSE_LINE);

        // Ennemis (sprite alien)
        for (const auto& e : enemies_) {
            if (e.isAlive()) {
                r.drawSprite(SpriteId::ALIEN, e.getX(), e.getY(), e.sizeX(), e.sizeY());
            }
        }

        // Projectiles
        for (const auto& b : bullets_) {
            if (b.isAlive()) {
                const uint16_t col = (b.getSpeed() < 0) ? Color565::YELLOW : Color565::RED_LOST;
                r.fillRect(b.getX(), b.getY(), b.sizeX(), b.sizeY(), col);
            }
        }

        // Vaisseau joueur (clignote pendant l'invulnérabilité après un coup reçu)
        const bool showShip = (invulnMs_ == 0U) || (((invulnMs_ / 100U) % 2U) == 0U);
        if (player_.isAlive() && showShip) {
            r.drawSprite(SpriteId::SHIP_PLAYER, player_.getX(), player_.getY(),
                         player_.sizeX(), player_.sizeY());
        }
    }

private:
    uint32_t nextRand() {
        rngState_ ^= rngState_ << 13;
        rngState_ ^= rngState_ >> 17;
        rngState_ ^= rngState_ << 5;
        return rngState_;
    }

    void spawnBullet(int16_t x, int16_t y, int16_t speed) {
        for (auto& b : bullets_) {
            if (!b.isAlive()) {
                b.spawn(x, y, speed, TOP_LIMIT, BULLET_MAX_Y);
                return;
            }
        }
    }

    void clearEnemyBullets() {
        for (auto& b : bullets_) {
            if (b.isAlive() && b.getSpeed() > 0) {
                b.kill();
            }
        }
    }

    void moveEnemies() {
        bool hitWall = false;
        for (const auto& e : enemies_) {
            if (!e.isAlive()) continue;
            if (enemyDir_ == 1 && e.getX() + e.sizeX() >= PANEL_WIDTH - 10) {
                hitWall = true;
                break;
            }
            if (enemyDir_ == -1 && e.getX() <= 10) {
                hitWall = true;
                break;
            }
        }

        if (hitWall) {
            enemyDir_ = static_cast<int8_t>(-enemyDir_);
            ++wallHits_;
            if (wallHits_ % 2 == 0 && enemySpeed_ < 5) {
                ++enemySpeed_;
            }
            for (auto& e : enemies_) {
                if (e.isAlive()) e.move(0, 18);
            }
        } else {
            const int16_t dx = static_cast<int16_t>(enemyDir_ * enemySpeed_);
            for (auto& e : enemies_) {
                if (e.isAlive()) e.move(dx, 0);
            }
        }
    }

    void launchEnemyBullet() {
        uint8_t activeEnemyBullets = 0;
        for (const auto& b : bullets_) {
            if (b.isAlive() && b.getSpeed() > 0) ++activeEnemyBullets;
        }
        if (activeEnemyBullets >= MAX_ENEMY_SHOTS) return;

        for (const auto& e : enemies_) {
            if (activeEnemyBullets >= MAX_ENEMY_SHOTS) break;
            if (e.isAlive() && (nextRand() % 1000U) < 2U) {
                const int16_t bx = static_cast<int16_t>(e.getX() + (e.sizeX() - Bullet::WIDTH) / 2);
                const int16_t by = static_cast<int16_t>(e.getY() + e.sizeY());
                spawnBullet(bx, by, 4);
                ++activeEnemyBullets;
            }
        }
    }

    void handleCollisions() {
        for (auto& b : bullets_) {
            if (!b.isAlive()) continue;
            if (b.isOutOfZone()) {
                b.kill();
                continue;
            }

            if (b.getSpeed() > 0 && invulnMs_ == 0U && player_.isAlive() && b.collides(player_)) {
                b.kill();
                if (loseLife()) {
                    clearEnemyBullets();
                    player_.setX((PANEL_WIDTH - PLAYER_W) / 2);
                    invulnMs_ = INVULN_DURATION;
                } else {
                    player_.kill();
                }
                return;
            }

            if (b.getSpeed() < 0) {
                for (auto& e : enemies_) {
                    if (e.isAlive() && b.collides(e)) {
                        e.kill();
                        b.kill();
                        addScore(100U);
                        break;
                    }
                }
            }
        }
    }

    void checkEndConditions() {
        uint8_t remaining = 0;
        for (const auto& e : enemies_) {
            if (!e.isAlive()) continue;
            ++remaining;
            if (player_.isAlive() && (e.getY() + e.sizeY() >= player_.getY())) {
                lives_ = 0U;
                stopAll();
                endGame(GameStatus::LOST);
                return;
            }
        }

        if (remaining == 0) {
            stopAll();
            endGame(GameStatus::WIN);
        } else if (!player_.isAlive()) {
            stopAll();
            endGame(GameStatus::LOST);
        }
    }

    void stopAll() {
        for (auto& e : enemies_) e.kill();
        for (auto& b : bullets_) b.kill();
    }

    Sprite player_;
    std::array<Entity, ENEMY_COUNT> enemies_{};
    std::array<Bullet, BULLET_POOL_SIZE> bullets_{};

    int16_t enemySpeed_ = 2;
    int8_t enemyDir_ = 1;
    uint16_t wallHits_ = 0U;

    uint32_t elapsedMs_  = 0U;
    uint32_t lastShotMs_ = 0U;
    uint32_t invulnMs_   = 0U;
    uint32_t bulletAcc_  = 0U;
    uint32_t enemyAcc_   = 0U;
    uint32_t logicAcc_   = 0U;
    uint32_t rngState_   = 0xA5A5F00DU;
};

} // namespace arcade