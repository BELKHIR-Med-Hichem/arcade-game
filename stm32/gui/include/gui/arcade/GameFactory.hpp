// GameFactory.hpp
#pragma once
#include "PongGame.hpp"
#include "SpaceInvadersGame.hpp"
#include "TronGame.hpp"

namespace arcade {

class GameFactory {
public:
    Game* selectAndReset(TypeGame type, uint32_t rngSeed = 1U) {
        switch (type) {
            case TypeGame::PONG:
                pong_.reset();
                return &pong_;
            case TypeGame::SPACEINVADERS:
                space_.seedRng(rngSeed);
                space_.reset();
                return &space_;
            case TypeGame::TRON:
                tron_.reset();
                return &tron_;
        }
        return nullptr;
    }

private:
    PongGame pong_;
    SpaceInvadersGame space_;
    TronGame tron_;
};

} // namespace arcade