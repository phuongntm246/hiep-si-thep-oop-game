#include "game/core/states/DefeatState.h"

#include "game/core/IBattleStateHost.h"
#include "game/core/ICombatObserver.h"

namespace game::core {

void DefeatState::enter() {
    host_.events().onBattleEnded(BattleOutcome::Defeat);
}

CommandResult DefeatState::handlePlayCard(const PlayCardCommand& /*cmd*/) { return CommandResult::BattleOver; }

CommandResult DefeatState::handleUsePotion(const UsePotionCommand& /*cmd*/) { return CommandResult::BattleOver; }

CommandResult DefeatState::endTurn() { return CommandResult::BattleOver; }

}  // namespace game::core
