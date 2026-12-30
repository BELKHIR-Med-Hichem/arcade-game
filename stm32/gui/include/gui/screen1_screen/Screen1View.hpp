#ifndef SCREEN1VIEW_HPP
#define SCREEN1VIEW_HPP

#include <gui_generated/screen1_screen/Screen1ViewBase.hpp>
#include <gui/screen1_screen/Screen1Presenter.hpp>
#include <gui/arcade/ArcadeController.hpp>
#include <gui/arcade/ArcadeWidget.hpp>

class Screen1View : public Screen1ViewBase {
public:
    Screen1View();
    ~Screen1View() override = default;

    void setupScreen() override;
    void tearDownScreen() override;
    void handleTickEvent() override;

private:
    void pollHardwareInputs(uint32_t nowMs);

    ArcadeWidget arcadeWidget_;
    uint32_t lastTickMs_ = 0;
    uint32_t lastMoveMs_ = 0;
    uint32_t userPressStartMs_ = 0;
    bool userWasPressed_ = false;
    bool userLongHandled_ = false;
    bool selWasPressed_ = false;
    bool ignoreSelUntilRelease_ = false;
    bool menuNavHeld_ = false;
};

#endif // SCREEN1VIEW_HPP