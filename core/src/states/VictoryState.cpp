#include "game/core/states/VictoryState.h"

#include "game/core/IBattleStateHost.h"
#include "game/core/ICombatObserver.h"
#include "game/core/Player.h"

namespace game::core {

void VictoryState::enter() {
    ICombatObserver& events = host_.events();
    Player& player = host_.hostPlayer();
    host_.triggerRelics(RelicTrigger::OnBattleWon);
    player.resetCombatState();  // battle-only Strength/Block do not carry over
    events.onBlockChanged(player, player.block());
    events.onStatusesChanged(player);
    events.onEnergyChanged(player.currentEnergy(), player.maxEnergy());
    events.onBattleEnded(BattleOutcome::Victory);
}

CommandResult VictoryState::handlePlayCard(const PlayCardCommand& /*cmd*/) { return CommandResult::BattleOver; }

CommandResult VictoryState::handleUsePotion(const UsePotionCommand& /*cmd*/) { return CommandResult::BattleOver; }

CommandResult VictoryState::endTurn() { return CommandResult::BattleOver; }

}  // namespace game::core
