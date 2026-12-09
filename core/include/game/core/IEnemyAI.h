#pragma once

#include "game/core/EnemyMove.h"

namespace game::core {

class Enemy;
class ICombatContext;

// Strategy: how an enemy picks its moves. Enemy holds one and never knows which.
class IEnemyAI {
public:
    virtual ~IEnemyAI() = default;
    virtual const EnemyMove& decideNextMove(const Enemy& self) = 0;  // pick and remember the next move
    virtual void executeMove(Enemy& self, ICombatContext& ctx) = 0;  // run the remembered move
};

}  // namespace game::core
