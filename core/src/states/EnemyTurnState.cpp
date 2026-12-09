#include "game/core/states/EnemyTurnState.h"

#include <vector>

#include "game/core/Enemy.h"
#include "game/core/IBattleStateHost.h"
#include "game/core/ICombatObserver.h"

namespace game::core {

void EnemyTurnState::enter() {
    ICombatObserver& events = host_.events();
    events.onTurnStarted(Side::Enemy, host_.turnCount());

    const std::vector<Enemy*> snapshot = host_.hostEnemies();
    for (Enemy* enemy : snapshot) {
        if (!enemy->isAlive()) continue;
        enemy->startTurn();
        events.onBlockChanged(*enemy, enemy->block());
        enemy->executeMove(host_.context());
        enemy->tickStatusesEndOfTurn();
        events.onStatusesChanged(*enemy);
        if (host_.checkBattleEnd()) return;  // the player died: remaining enemies do not act
    }
    host_.requestTransition(BattlePhase::PlayerTurn);
}

CommandResult EnemyTurnState::handlePlayCard(const PlayCardCommand& /*cmd*/) { return CommandResult::NotPlayerTurn; }

CommandResult EnemyTurnState::handleUsePotion(const UsePotionCommand& /*cmd*/) { return CommandResult::NotPlayerTurn; }

CommandResult EnemyTurnState::endTurn() { return CommandResult::NotPlayerTurn; }

}  // namespace game::core
