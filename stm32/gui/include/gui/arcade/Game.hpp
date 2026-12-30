// Game.hpp
#pragma once
#include "ArcadeConfig.hpp"
#include "IRenderer.hpp"
#include <cstdint>

namespace arcade {

class Game {
public:
    static constexpr uint8_t MAX_LIVES = 3U;

    virtual ~Game() = default;

    bool isAlive() const { return alive_; }
    bool isPause() const { return pause_; }
    void togglePlayPause() { pause_ = !pause_; }
    GameStatus getStatus() const { return status_; }
    uint32_t getScore() const { return score_; }
    uint8_t getLives() const { return lives_; }

    virtual void reset() = 0;
    virtual void update(uint32_t dt_ms) = 0;
    virtual void render(IRenderer& renderer) const = 0;

    virtual void moveLeft() = 0;
    virtual void moveRight() = 0;
    virtual void moveUp() {}
    virtual void moveDown() {}
    virtual void launchPlayerBullet() {}

protected:
    void resetBase() {
        alive_  = true;
        pause_  = false;
        status_ = GameStatus::PLAY;
        score_  = 0U;
        lives_  = MAX_LIVES;
    }

    void addScore(uint32_t points) {
        score_ += points;
    }

    // Retire 1 vie et renvoie true s'il reste au moins 1 vie
    bool loseLife() {
        if (lives_ > 0U) {
            --lives_;
        }
        return lives_ > 0U;
    }

    void endGame(GameStatus endStatus) {
        status_ = endStatus;
        alive_  = false;
    }

    bool alive_ = true;
    bool pause_ = false;
    GameStatus status_ = GameStatus::PLAY;
    uint32_t score_ = 0U;
    uint8_t lives_  = MAX_LIVES;
};

} // namespace arcade