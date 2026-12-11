#pragma once

#include "game/core/IBattleState.h"
#include "game/core/Types.h"

namespace game::core {

// Command pattern: a player request as an object. CombatEngine::execute hands it the current battle state, so
// the engine never knows which request it runs, and the state decides whether the request is allowed in its
// phase. The state handlers are Visitor-style double dispatch (one handleX per request kind): a new request
// built from the existing handlers is just a new subclass (OCP), while a request needing a new kind of state
// operation also adds a handler to IBattleState and its four states.
class IBattleCommand {
public:
    virtual ~IBattleCommand() = default;
    virtual CommandResult execute(IBattleState& state) const = 0;
};

}  // namespace game::core
