// TouchGFXRenderer.hpp
#pragma once
#include "IRenderer.hpp"
#include <images/BitmapDatabase.hpp>
#include <touchgfx/Bitmap.hpp>
#include <touchgfx/Color.hpp>
#include <touchgfx/hal/HAL.hpp>
#include <algorithm>
#include <cstdlib>

class TouchGFXRenderer final : public arcade::IRenderer {
public:
    TouchGFXRenderer(int16_t originX, int16_t originY, const touchgfx::Rect& dirtyArea)
        : originX_(originX), originY_(originY), dirty_(dirtyArea) {}

    void beginFrame() override {}
    void endFrame() override {}

    void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) override {
        if (w <= 0 || h <= 0) return;
        touchgfx::Rect r(x, y, w, h);
        r &= dirty_;
        if (r.isEmpty()) return;
        r.x += originX_;
        r.y += originY_;
        touchgfx::HAL::lcd().fillRect(r, from565(color), 255);
    }

    void drawRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) override {
        fillRect(x, y, w, 1, color);
        fillRect(x, static_cast<int16_t>(y + h - 1), w, 1, color);
        fillRect(x, y, 1, h, color);
        fillRect(static_cast<int16_t>(x + w - 1), y, 1, h, color);
    }

    void drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color) override {
        if (y0 == y1) {
            const int16_t xMin = std::min(x0, x1);
            fillRect(xMin, y0, static_cast<int16_t>(std::abs(x1 - x0) + 1), 1, color);
        } else if (x0 == x1) {
            const int16_t yMin = std::min(y0, y1);
            fillRect(x0, yMin, 1, static_cast<int16_t>(std::abs(y1 - y0) + 1), color);
        }
    }

    void fillCircle(int16_t cx, int16_t cy, int16_t r, uint16_t color) override {
        for (int16_t dy = -r; dy <= r; ++dy) {
            int16_t dx = 0;
            while ((dx + 1) * (dx + 1) + dy * dy <= r * r) {
                ++dx;
            }
            fillRect(static_cast<int16_t>(cx - dx), static_cast<int16_t>(cy + dy),
                     static_cast<int16_t>(2 * dx + 1), 1, color);
        }
    }

    void drawSprite(arcade::SpriteId id, int16_t x, int16_t y, int16_t w, int16_t h) override {
        const touchgfx::BitmapId bmpId = mapSprite(id);
        if (bmpId == BITMAP_INVALID) {
            fillRect(x, y, w, h, arcade::Color565::WHITE);
            return;
        }

        const touchgfx::Bitmap bmp(bmpId);
        const int16_t bmpW = static_cast<int16_t>(bmp.getWidth());
        const int16_t bmpH = static_cast<int16_t>(bmp.getHeight());
        const int16_t drawX = static_cast<int16_t>(x + (w - bmpW) / 2);
        const int16_t drawY = static_cast<int16_t>(y + (h - bmpH) / 2);

        const touchgfx::Rect spriteRect(drawX, drawY, bmpW, bmpH);
        const touchgfx::Rect clipped = spriteRect & dirty_;
        if (clipped.isEmpty()) return;

        const touchgfx::Rect bmpDirty(clipped.x - drawX, clipped.y - drawY,
                                      clipped.width, clipped.height);
        touchgfx::HAL::lcd().drawPartialBitmap(bmp, originX_ + drawX, originY_ + drawY,
                                               bmpDirty, 255);
    }

    void drawText(int16_t x, int16_t y, const char* text, uint16_t color, uint8_t scale = 1) override {
        if (!text) return;
        int16_t cursorX = x;
        for (const char* p = text; *p != '\0'; ++p) {
            uint8_t cols[5] = {0, 0, 0, 0, 0};
            getGlyph(*p, cols);
            for (int16_t col = 0; col < 5; ++col) {
                for (int16_t row = 0; row < 7; ++row) {
                    if ((cols[col] >> row) & 1U) {
                        fillRect(static_cast<int16_t>(cursorX + col * scale),
                                 static_cast<int16_t>(y + row * scale),
                                 scale, scale, color);
                    }
                }
            }
            cursorX = static_cast<int16_t>(cursorX + 6 * scale);
        }
    }

private:
    static touchgfx::colortype from565(uint16_t c) {
        const uint8_t r = static_cast<uint8_t>(((c >> 11) & 0x1FU) * 255U / 31U);
        const uint8_t g = static_cast<uint8_t>(((c >> 5)  & 0x3FU) * 255U / 63U);
        const uint8_t b = static_cast<uint8_t>((c & 0x1FU) * 255U / 31U);
        return touchgfx::Color::getColorFromRGB(r, g, b);
    }

    static touchgfx::BitmapId mapSprite(arcade::SpriteId id) {
            switch (id) {
                case arcade::SpriteId::SHIP_PLAYER:       return BITMAP_SHIP_ID;
                case arcade::SpriteId::ALIEN:             return BITMAP_ALIEN_ID;
                case arcade::SpriteId::BIKE_BLUE_UP:      return BITMAP_BLUE_MOTO_UP_ID;
                case arcade::SpriteId::BIKE_BLUE_DOWN:    return BITMAP_BLUE_MOTO_DOWN_ID;
                case arcade::SpriteId::BIKE_BLUE_LEFT:    return BITMAP_BLUE_MOTO_LEFT_ID;
                case arcade::SpriteId::BIKE_BLUE_RIGHT:   return BITMAP_BLUE_MOTO_RIGHT_ID;
                case arcade::SpriteId::BIKE_YELLOW_UP:    return BITMAP_YELLOW_MOTO_UP_ID;
                case arcade::SpriteId::BIKE_YELLOW_DOWN:  return BITMAP_YELLOW_MOTO_DOWN_ID;
                case arcade::SpriteId::BIKE_YELLOW_LEFT:  return BITMAP_YELLOW_MOTO_LEFT_ID;
                case arcade::SpriteId::BIKE_YELLOW_RIGHT: return BITMAP_YELLOW_MOTO_RIGHT_ID;
            }
            return BITMAP_INVALID;
     }

    static void getGlyph(char c, uint8_t out[5]) {
        if (c >= 'a' && c <= 'z') {
            c = static_cast<char>(c - 'a' + 'A');
        }
        auto set = [&](uint8_t a, uint8_t b, uint8_t d, uint8_t e, uint8_t f) {
            out[0] = a; out[1] = b; out[2] = d; out[3] = e; out[4] = f;
        };
        switch (c) {
            case 'A': set(0x7E, 0x11, 0x11, 0x11, 0x7E); break;
            case 'B': set(0x7F, 0x49, 0x49, 0x49, 0x36); break;
            case 'C': set(0x3E, 0x41, 0x41, 0x41, 0x22); break;
            case 'D': set(0x7F, 0x41, 0x41, 0x22, 0x1C); break;
            case 'E': set(0x7F, 0x49, 0x49, 0x49, 0x41); break;
            case 'F': set(0x7F, 0x09, 0x09, 0x09, 0x01); break;
            case 'G': set(0x3E, 0x41, 0x49, 0x49, 0x7A); break;
            case 'H': set(0x7F, 0x08, 0x08, 0x08, 0x7F); break;
            case 'I': set(0x00, 0x41, 0x7F, 0x41, 0x00); break;
            case 'J': set(0x20, 0x40, 0x41, 0x3F, 0x01); break;
            case 'K': set(0x7F, 0x08, 0x14, 0x22, 0x41); break;
            case 'L': set(0x7F, 0x40, 0x40, 0x40, 0x40); break;
            case 'M': set(0x7F, 0x02, 0x0C, 0x02, 0x7F); break;
            case 'N': set(0x7F, 0x04, 0x08, 0x10, 0x7F); break;
            case 'O': set(0x3E, 0x41, 0x41, 0x41, 0x3E); break;
            case 'P': set(0x7F, 0x09, 0x09, 0x09, 0x06); break;
            case 'Q': set(0x3E, 0x41, 0x51, 0x21, 0x5E); break;
            case 'R': set(0x7F, 0x09, 0x19, 0x29, 0x46); break;
            case 'S': set(0x46, 0x49, 0x49, 0x49, 0x31); break;
            case 'T': set(0x01, 0x01, 0x7F, 0x01, 0x01); break;
            case 'U': set(0x3F, 0x40, 0x40, 0x40, 0x3F); break;
            case 'V': set(0x1F, 0x20, 0x40, 0x20, 0x1F); break;
            case 'W': set(0x3F, 0x40, 0x38, 0x40, 0x3F); break;
            case 'X': set(0x63, 0x14, 0x08, 0x14, 0x63); break;
            case 'Y': set(0x07, 0x08, 0x70, 0x08, 0x07); break;
            case 'Z': set(0x61, 0x51, 0x49, 0x45, 0x43); break;
            case '0': set(0x3E, 0x51, 0x49, 0x45, 0x3E); break;
            case '1': set(0x00, 0x42, 0x7F, 0x40, 0x00); break;
            case '2': set(0x42, 0x61, 0x51, 0x49, 0x46); break;
            case '3': set(0x21, 0x41, 0x45, 0x4B, 0x31); break;
            case '4': set(0x18, 0x14, 0x12, 0x7F, 0x10); break;
            case '5': set(0x27, 0x45, 0x45, 0x45, 0x39); break;
            case '6': set(0x3C, 0x4A, 0x49, 0x49, 0x30); break;
            case '7': set(0x01, 0x71, 0x09, 0x05, 0x03); break;
            case '8': set(0x36, 0x49, 0x49, 0x49, 0x36); break;
            case '9': set(0x06, 0x49, 0x49, 0x29, 0x1E); break;
            case '>': set(0x41, 0x22, 0x14, 0x08, 0x00); break;
            case ':': set(0x00, 0x36, 0x36, 0x00, 0x00); break;
            case '/': set(0x20, 0x10, 0x08, 0x04, 0x02); break;
            case '-': set(0x08, 0x08, 0x08, 0x08, 0x08); break;
            case '.': set(0x00, 0x60, 0x60, 0x00, 0x00); break;
            case '[': set(0x00, 0x7F, 0x41, 0x41, 0x00); break;
            case ']': set(0x00, 0x41, 0x41, 0x7F, 0x00); break;
            case '!': set(0x00, 0x00, 0x5F, 0x00, 0x00); break;
            default:  set(0x00, 0x00, 0x00, 0x00, 0x00); break;
        }
    }

    int16_t originX_;
    int16_t originY_;
    touchgfx::Rect dirty_;
};