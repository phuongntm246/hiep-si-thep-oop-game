#pragma once

#include "game/core/EnemyMove.h"

namespace game::core {

class Enemy;
class ICombatContext;

// Strategy: how an enemy picks its moves. Enemy holds one and never knows which. The AI is the single source
// of the planned move: Enemy shows plannedMove()'s intent, so the shown intent is always the move that runs.
class IEnemyAI {
public:
    virtual ~IEnemyAI() = default;
    virtual void decideNextMove(const Enemy& self) = 0;               // pick and remember the next move
    virtual const EnemyMove* plannedMove() const noexcept = 0;       // remembered move; nullptr before the first pick
    virtual void executeMove(Enemy& self, ICombatContext& ctx) = 0;  // run the remembered move (may re-plan first)
};

}  // namespace game::core
