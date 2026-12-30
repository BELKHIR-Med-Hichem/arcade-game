// ArcadeWidget.hpp
#pragma once
#include "ArcadeController.hpp"
#include "TouchGFXRenderer.hpp"
#include <touchgfx/widgets/Widget.hpp>

class ArcadeWidget final : public touchgfx::Widget {
public:
    void setController(const arcade::ArcadeController* ctrl) { ctrl_ = ctrl; }

    void draw(const touchgfx::Rect& invalidatedArea) const override {
        if (!ctrl_) return;
        touchgfx::Rect absRect(0, 0, getWidth(), getHeight());
        translateRectToAbsolute(absRect);

        TouchGFXRenderer renderer(absRect.x, absRect.y, invalidatedArea);
        ctrl_->render(renderer);
    }

    touchgfx::Rect getSolidRect() const override {
        return touchgfx::Rect(0, 0, getWidth(), getHeight());
    }

private:
    const arcade::ArcadeController* ctrl_ = nullptr;
};