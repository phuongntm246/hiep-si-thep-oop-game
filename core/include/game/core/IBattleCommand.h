#pragma once

#include "game/core/IBattleState.h"
#include "game/core/Types.h"

namespace game::core {

// Command pattern: a player request as an object. CombatEngine::execute hands it the current battle state, so
// the engine never knows which request it runs (OCP: a new request is a new subclass) and the state still
// decides whether the request is allowed in its phase.
class IBattleCommand {
public:
    virtual ~IBattleCommand() = default;
    virtual CommandResult execute(IBattleState& state) const = 0;
};

}  // namespace game::core
