// IRenderer.hpp
#pragma once
#include "ArcadeConfig.hpp"
#include <cstdint>

namespace arcade {

class IRenderer {
public:
    virtual ~IRenderer() = default;

    virtual void beginFrame() = 0;
    virtual void endFrame() = 0;

    virtual void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) = 0;
    virtual void drawRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) = 0;
    virtual void drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color) = 0;
    virtual void fillCircle(int16_t cx, int16_t cy, int16_t r, uint16_t color) = 0;
    virtual void drawText(int16_t x, int16_t y, const char* text, uint16_t color, uint8_t scale = 1) = 0;
    virtual void drawSprite(SpriteId id, int16_t x, int16_t y, int16_t w, int16_t h) = 0;
};

} // namespace arcade