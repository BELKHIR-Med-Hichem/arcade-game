#include <gui/screen1_screen/Screen1View.hpp>

#ifndef SIMULATOR
#include "main.h"
#endif

static arcade::ArcadeController gArcadeController;

Screen1View::Screen1View() = default;

void Screen1View::setupScreen() {
    Screen1ViewBase::setupScreen();

    arcadeWidget_.setPosition((800 - arcade::PANEL_WIDTH) / 2, 0,
                              arcade::PANEL_WIDTH, arcade::PANEL_HEIGHT);
    arcadeWidget_.setController(&gArcadeController);
    add(arcadeWidget_);

#ifndef SIMULATOR
    lastTickMs_ = HAL_GetTick();
#else
    lastTickMs_ = 0;
#endif
}

void Screen1View::tearDownScreen() {
    Screen1ViewBase::tearDownScreen();
}

void Screen1View::handleTickEvent() {
#ifndef SIMULATOR
    const uint32_t now = HAL_GetTick();
    const uint32_t dt  = now - lastTickMs_;
    lastTickMs_ = now;
    pollHardwareInputs(now);
#else
    lastTickMs_ += 16U;
    const uint32_t dt = 16U;
#endif

    gArcadeController.update(dt);
    arcadeWidget_.invalidate();
}

void Screen1View::pollHardwareInputs(uint32_t nowMs) {
#ifndef SIMULATOR
    // --- Bouton bleu USER (PC13, actif HAUT) ---
    const bool userPressed = (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_13) == GPIO_PIN_SET);
    if (userPressed && !userWasPressed_) {
        userPressStartMs_ = nowMs;
        userLongHandled_  = false;
    } else if (userPressed && userWasPressed_ && !userLongHandled_) {
        if (!gArcadeController.isInMenu() && (nowMs - userPressStartMs_) >= 600U) {
            gArcadeController.handleInput(arcade::InputAction::MENU, nowMs);
            userLongHandled_ = true;
        }
    } else if (!userPressed && userWasPressed_) {
        if (!userLongHandled_ && (nowMs - userPressStartMs_) >= 30U) {
            gArcadeController.handleInput(arcade::InputAction::PLAY_PAUSE, nowMs);
        }
    }
    userWasPressed_ = userPressed;

    // --- Joystick clic central (PK2, actif BAS) ---
    const bool selPressed = (HAL_GPIO_ReadPin(GPIOK, GPIO_PIN_2) == GPIO_PIN_RESET);
    if (!selPressed) {
        ignoreSelUntilRelease_ = false;
    }

    if (!ignoreSelUntilRelease_) {
        if (gArcadeController.isActivelyPlaying()) {
            if (selPressed) {
                gArcadeController.handleInput(arcade::InputAction::FIRE, nowMs);
            }
        } else if (selPressed && !selWasPressed_) {
            gArcadeController.handleInput(arcade::InputAction::CONFIRM, nowMs);
            ignoreSelUntilRelease_ = true;
        }
    }
    selWasPressed_ = selPressed;

    // --- Joystick 4 directions (PK3..PK6, actif BAS) ---
    const bool left  = (HAL_GPIO_ReadPin(GPIOK, GPIO_PIN_4) == GPIO_PIN_RESET);
    const bool right = (HAL_GPIO_ReadPin(GPIOK, GPIO_PIN_5) == GPIO_PIN_RESET);
    const bool up    = (HAL_GPIO_ReadPin(GPIOK, GPIO_PIN_6) == GPIO_PIN_RESET);
    const bool down  = (HAL_GPIO_ReadPin(GPIOK, GPIO_PIN_3) == GPIO_PIN_RESET);

    if (gArcadeController.isInMenu()) {
        const bool anyDir = left || right || up || down;
        if (!anyDir) {
            menuNavHeld_ = false;
            return;
        }
        // Navigation fluide dans le menu : instantanée au premier appui, puis toutes les 220 ms
        if (menuNavHeld_ && (nowMs - lastMoveMs_) < 220U) {
            return;
        }
        if (up || left) {
            gArcadeController.handleInput(arcade::InputAction::UP, nowMs);
        } else if (down || right) {
            gArcadeController.handleInput(arcade::InputAction::DOWN, nowMs);
        }
        menuNavHeld_ = true;
        lastMoveMs_ = nowMs;
        return;
    }

    // Cadence en jeu (35 ms)
    if ((nowMs - lastMoveMs_) < 35U) return;

    bool moved = false;
    if (left) {
        gArcadeController.handleInput(arcade::InputAction::LEFT, nowMs);
        moved = true;
    } else if (right) {
        gArcadeController.handleInput(arcade::InputAction::RIGHT, nowMs);
        moved = true;
    } else if (up) {
        gArcadeController.handleInput(arcade::InputAction::UP, nowMs);
        moved = true;
    } else if (down) {
        gArcadeController.handleInput(arcade::InputAction::DOWN, nowMs);
        moved = true;
    }

    if (moved) {
        lastMoveMs_ = nowMs;
    }
#else
    (void)nowMs;
#endif
}