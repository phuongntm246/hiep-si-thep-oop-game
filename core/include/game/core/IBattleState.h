#pragma once

#include "game/core/Types.h"

namespace game::core {

class PlayCardCommand;
class UsePotionCommand;

// State pattern: each battle phase answers player requests its own way, so the engine has no phase switch.
class IBattleState {
public:
    virtual ~IBattleState() = default;
    virtual BattlePhase phase() const = 0;
    virtual void enter() = 0;
    virtual CommandResult handlePlayCard(const PlayCardCommand& cmd) = 0;
    virtual CommandResult handleUsePotion(const UsePotionCommand& cmd) = 0;
    virtual CommandResult endTurn() = 0;
};

}  // namespace game::core
