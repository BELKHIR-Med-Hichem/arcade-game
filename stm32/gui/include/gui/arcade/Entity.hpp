// Entity.hpp
#pragma once
#include <cstdint>

namespace arcade {

class Entity {
public:
    Entity() = default;
    Entity(int16_t x, int16_t y, int16_t w, int16_t h)
        : x_(x), y_(y), w_(w), h_(h), alive_(true) {}

    int16_t getX() const { return x_; }
    int16_t getY() const { return y_; }
    int16_t sizeX() const { return w_; }
    int16_t sizeY() const { return h_; }
    bool isAlive() const { return alive_; }

    void setX(int16_t x) { x_ = x; }
    void setY(int16_t y) { y_ = y; }
    void setSize(int16_t w, int16_t h) { w_ = w; h_ = h; }
    void reset(int16_t x, int16_t y, int16_t w, int16_t h) {
        x_ = x; y_ = y; w_ = w; h_ = h; alive_ = true;
    }

    void kill() { alive_ = false; }

    virtual void move(int16_t dx, int16_t dy) {
        x_ = static_cast<int16_t>(x_ + dx);
        y_ = static_cast<int16_t>(y_ + dy);
    }

    bool collides(const Entity& other) const {
        if (!alive_ || !other.alive_) return false;
        const int16_t xp1 = static_cast<int16_t>(x_ + w_);
        const int16_t yp1 = static_cast<int16_t>(y_ + h_);
        const int16_t xp2 = static_cast<int16_t>(other.x_ + other.w_);
        const int16_t yp2 = static_cast<int16_t>(other.y_ + other.h_);
        return !(other.x_ >= xp1 || x_ >= xp2 || other.y_ >= yp1 || y_ >= yp2);
    }

protected:
    int16_t x_ = 0;
    int16_t y_ = 0;
    int16_t w_ = 0;
    int16_t h_ = 0;
    bool alive_ = false;
};

class Sprite : public Entity {
public:
    Sprite() = default;

    void init(int16_t x, int16_t y, int16_t w, int16_t h, int16_t maxPositionX, int16_t speed = 10) {
        reset(x, y, w, h);
        maxPositionX_ = maxPositionX;
        speed_ = speed;
    }

    void moveRight() {
        const int16_t limit = static_cast<int16_t>(maxPositionX_ - w_ - 4);
        const int16_t nextX = (x_ + speed_ < limit) ? static_cast<int16_t>(x_ + speed_) : limit;
        move(static_cast<int16_t>(nextX - x_), 0);
    }

    void moveLeft() {
        const int16_t nextX = (x_ - speed_ > 4) ? static_cast<int16_t>(x_ - speed_) : 4;
        move(static_cast<int16_t>(nextX - x_), 0);
    }

private:
    int16_t maxPositionX_ = 480;
    int16_t speed_ = 10;
};

class Bullet : public Entity {
public:
    static constexpr int16_t WIDTH  = 6;
    static constexpr int16_t HEIGHT = 16;

    Bullet() = default;

    void spawn(int16_t x, int16_t y, int16_t speed, int16_t minY, int16_t maxY) {
        reset(x, y, WIDTH, HEIGHT);
        speed_ = speed;
        minY_ = minY;
        maxY_ = maxY;
    }

    int16_t getSpeed() const { return speed_; }

    void step() {
        if (!alive_) return;
        const int16_t newY = static_cast<int16_t>(y_ + speed_);
        if (newY >= minY_ && newY <= maxY_) {
            y_ = newY;
        }
    }

    bool isOutOfZone() const {
        const int16_t newY = static_cast<int16_t>(y_ + speed_);
        return (newY < minY_) || (newY > maxY_);
    }

private:
    int16_t speed_ = 0;
    int16_t minY_  = 0;
    int16_t maxY_  = 460;
};

} // namespace arcade