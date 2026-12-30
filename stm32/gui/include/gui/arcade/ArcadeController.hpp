// ArcadeController.hpp
#pragma once
#include "GameFactory.hpp"
#include <cstdio>
#include <cstring>

namespace arcade {

class ArcadeController {
public:
    ArcadeController() = default;

    bool isInMenu() const { return inMenu_; }

    bool isActivelyPlaying() const {
        return !inMenu_ && currentGame_ && currentGame_->isAlive() && !currentGame_->isPause();
    }

    void handleInput(InputAction action, uint32_t tickSeed = 0U) {
        // --- MODE MENU ---
        if (inMenu_) {
            switch (action) {
                case InputAction::UP:
                case InputAction::LEFT:
                    menuIndex_ = (menuIndex_ == 0U) ? 2U : static_cast<uint8_t>(menuIndex_ - 1U);
                    break;
                case InputAction::DOWN:
                case InputAction::RIGHT:
                    menuIndex_ = static_cast<uint8_t>((menuIndex_ + 1U) % 3U);
                    break;
                case InputAction::CONFIRM:
                case InputAction::PLAY_PAUSE:
                    selectedType_ = static_cast<TypeGame>(menuIndex_);
                    startSelectedGame(tickSeed);
                    inMenu_ = false;
                    break;
                default:
                    break;
            }
            return;
        }

        // Retour direct au menu depuis n'importe quel jeu
        if (action == InputAction::MENU) {
            inMenu_ = true;
            currentGame_ = nullptr;
            return;
        }

        if (action == InputAction::NEXT_GAME) {
            selectedType_ = static_cast<TypeGame>((static_cast<uint8_t>(selectedType_) + 1U) % 3U);
            menuIndex_ = static_cast<uint8_t>(selectedType_);
            startSelectedGame(tickSeed);
            return;
        }

        // --- FIN DE PARTIE (WIN / LOST) ---
        if (!currentGame_ || !currentGame_->isAlive()) {
            if (action == InputAction::CONFIRM) {
                startSelectedGame(tickSeed); // Rejouer
            } else if (action == InputAction::PLAY_PAUSE) {
                inMenu_ = true;              // Retour au menu
                currentGame_ = nullptr;
            }
            return;
        }

        // --- JEU EN PAUSE ---
        if (currentGame_->isPause()) {
            if (action == InputAction::PLAY_PAUSE) {
                currentGame_->togglePlayPause(); // Reprendre
            } else if (action == InputAction::CONFIRM) {
                inMenu_ = true;                  // Retour au menu
                currentGame_ = nullptr;
            }
            return;
        }

        // --- JEU EN COURS ---
        switch (action) {
            case InputAction::PLAY_PAUSE: currentGame_->togglePlayPause(); break;
            case InputAction::LEFT:       currentGame_->moveLeft(); break;
            case InputAction::RIGHT:      currentGame_->moveRight(); break;
            case InputAction::UP:         currentGame_->moveUp(); break;
            case InputAction::DOWN:       currentGame_->moveDown(); break;
            case InputAction::FIRE:       currentGame_->launchPlayerBullet(); break;
            default: break;
        }
    }

    void update(uint32_t dt_ms) {
        if (inMenu_) return;
        if (dt_ms > 50U) dt_ms = 50U;
        if (currentGame_) {
            currentGame_->update(dt_ms);
        }
    }

    void render(IRenderer& r) const {
        r.beginFrame();

        if (inMenu_) {
            renderMenu(r);
            r.endFrame();
            return;
        }

        if (currentGame_) {
            currentGame_->render(r);
        } else {
            r.fillRect(0, 0, PANEL_WIDTH, PANEL_HEIGHT, Color565::BG_DARK);
        }

        // --- BARRE HUD SUPÉRIEURE (34 px) ---
        r.fillRect(0, 0, PANEL_WIDTH, HUD_HEIGHT, Color565::HUD_BG);
        r.drawLine(0, HUD_HEIGHT, PANEL_WIDTH, HUD_HEIGHT, Color565::HUD_BORDER);

        // Nom du jeu (gauche)
        r.drawText(8, 10, gameNameShort(selectedType_), Color565::WHITE, 2);

        // Score + Vies (centre)
        if (currentGame_) {
            char scoreBuf[16];
            std::snprintf(scoreBuf, sizeof(scoreBuf), "SC:%lu",
                          static_cast<unsigned long>(currentGame_->getScore()));
            r.drawText(176, 10, scoreBuf, Color565::YELLOW, 2);

            const uint8_t lives = currentGame_->getLives();
            for (uint8_t i = 0U; i < Game::MAX_LIVES; ++i) {
                const uint16_t heartCol = (i < lives) ? Color565::RED_LOST : Color565::HUD_BORDER;
                drawHeart(r, static_cast<int16_t>(308 + i * 18), 12, heartCol);
            }
        }

        // État lecture / pause (droite)
        const char* btnText = (!currentGame_ || !currentGame_->isAlive() || currentGame_->isPause())
                                  ? "[PLAY]" : "[PAUSE]";
        r.drawText(PANEL_WIDTH - 92, 10, btnText, Color565::LIGHT_BLUE, 2);

        // --- BANNIÈRE PAUSE ---
        if (currentGame_ && currentGame_->isAlive() && currentGame_->isPause()) {
            r.fillRect(70, 175, 340, 130, Color565::BG_DARK);
            r.drawRect(70, 175, 340, 130, Color565::CYAN);
            r.drawText(195, 195, "PAUSE", Color565::YELLOW, 3);
            r.drawText(162, 238, "USER : RESUME", Color565::WHITE, 2);
            r.drawText(168, 268, "CLICK : MENU", Color565::LIGHT_BLUE, 2);
        }

        // --- BANNIÈRE FIN DE PARTIE (WIN / LOST) ---
        if (currentGame_ && !currentGame_->isAlive()) {
            r.fillRect(70, 155, 340, 165, Color565::BG_DARK);
            r.drawRect(70, 155, 340, 165, Color565::HUD_BORDER);

            if (currentGame_->getStatus() == GameStatus::WIN) {
                r.drawText(159, 172, "YOU WIN !", Color565::GREEN_WIN, 3);
            } else if (currentGame_->getStatus() == GameStatus::LOST) {
                r.drawText(150, 172, "YOU LOST !", Color565::RED_LOST, 3);
            }

            char finalScore[24];
            std::snprintf(finalScore, sizeof(finalScore), "SCORE : %lu",
                          static_cast<unsigned long>(currentGame_->getScore()));
            const int16_t scoreW = static_cast<int16_t>(std::strlen(finalScore) * 12U);
            r.drawText(static_cast<int16_t>((PANEL_WIDTH - scoreW) / 2), 214,
                       finalScore, Color565::YELLOW, 2);

            r.drawText(156, 252, "CLICK : REPLAY", Color565::WHITE, 2);
            r.drawText(174, 282, "USER : MENU", Color565::LIGHT_BLUE, 2);
        }

        r.endFrame();
    }

private:
    static void drawHeart(IRenderer& r, int16_t x, int16_t y, uint16_t color) {
        // Cœur pixel-art 11 x 9 px
        r.fillRect(static_cast<int16_t>(x + 1), static_cast<int16_t>(y + 0), 3, 1, color);
        r.fillRect(static_cast<int16_t>(x + 7), static_cast<int16_t>(y + 0), 3, 1, color);
        r.fillRect(static_cast<int16_t>(x + 0), static_cast<int16_t>(y + 1), 5, 1, color);
        r.fillRect(static_cast<int16_t>(x + 6), static_cast<int16_t>(y + 1), 5, 1, color);
        r.fillRect(static_cast<int16_t>(x + 0), static_cast<int16_t>(y + 2), 11, 2, color);
        r.fillRect(static_cast<int16_t>(x + 1), static_cast<int16_t>(y + 4), 9, 1, color);
        r.fillRect(static_cast<int16_t>(x + 2), static_cast<int16_t>(y + 5), 7, 1, color);
        r.fillRect(static_cast<int16_t>(x + 3), static_cast<int16_t>(y + 6), 5, 1, color);
        r.fillRect(static_cast<int16_t>(x + 4), static_cast<int16_t>(y + 7), 3, 1, color);
        r.fillRect(static_cast<int16_t>(x + 5), static_cast<int16_t>(y + 8), 1, 1, color);
    }

    void renderMenu(IRenderer& r) const {
        r.fillRect(0, 0, PANEL_WIDTH, PANEL_HEIGHT, Color565::BG_DARK);
        r.drawRect(6, 6, PANEL_WIDTH - 12, PANEL_HEIGHT - 12, Color565::HUD_BORDER);

        r.drawText(142, 36, "ARCADE MENU", Color565::CYAN, 3);
        r.drawLine(60, 72, PANEL_WIDTH - 60, 72, Color565::HUD_BORDER);
        r.drawText(163, 88, "SELECT A GAME", Color565::LIGHT_BLUE, 2);

        static const char* const labels[3] = {
            "PONG",
            "SPACE INVADERS",
            "TRON"
        };

        for (uint8_t i = 0; i < 3U; ++i) {
            const int16_t boxX = 70;
            const int16_t boxY = static_cast<int16_t>(136 + i * 82);
            const int16_t boxW = 340;
            const int16_t boxH = 62;
            const bool selected = (i == menuIndex_);

            r.fillRect(boxX, boxY, boxW, boxH,
                       selected ? Color565::HUD_BG : Color565::PONG_BG);
            r.drawRect(boxX, boxY, boxW, boxH,
                       selected ? Color565::YELLOW : Color565::HUD_BORDER);

            if (selected) {
                r.drawRect(static_cast<int16_t>(boxX + 1), static_cast<int16_t>(boxY + 1),
                           static_cast<int16_t>(boxW - 2), static_cast<int16_t>(boxH - 2),
                           Color565::YELLOW);
                r.drawText(static_cast<int16_t>(boxX + 18), static_cast<int16_t>(boxY + 24),
                           ">", Color565::YELLOW, 2);
            }

            r.drawText(static_cast<int16_t>(boxX + 46), static_cast<int16_t>(boxY + 24),
                       labels[i], selected ? Color565::WHITE : Color565::LIGHT_BLUE, 2);
        }

        r.drawText(120, 404, "JOY UP/DOWN : SELECT", Color565::LIGHT_BLUE, 2);
        r.drawText(120, 432, "CLICK / USER : START", Color565::GREEN_WIN, 2);
    }

    void startSelectedGame(uint32_t seed) {
        currentGame_ = factory_.selectAndReset(selectedType_, seed);
    }

    static const char* gameNameShort(TypeGame t) {
        switch (t) {
            case TypeGame::PONG:          return "PONG";
            case TypeGame::SPACEINVADERS: return "INVADERS";
            case TypeGame::TRON:          return "TRON";
        }
        return "";
    }

    GameFactory factory_;
    Game* currentGame_ = nullptr;
    TypeGame selectedType_ = TypeGame::PONG;
    uint8_t menuIndex_ = 0U;
    bool inMenu_ = true;
};

} // namespace arcade