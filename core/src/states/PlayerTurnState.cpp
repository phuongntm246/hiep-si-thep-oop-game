#include "game/core/states/PlayerTurnState.h"

#include <memory>

#include "game/core/CombatRules.h"
#include "game/core/Commands.h"
#include "game/core/DeckManager.h"
#include "game/core/Enemy.h"
#include "game/core/IBattleStateHost.h"
#include "game/core/ICombatContext.h"
#include "game/core/ICombatObserver.h"
#include "game/core/Player.h"

namespace game::core {

void PlayerTurnState::enter() {
    ICombatObserver& events = host_.events();
    Player& player = host_.hostPlayer();
    const int turn = host_.incrementTurn();

    player.startTurn();
    events.onBlockChanged(player, player.block());
    events.onEnergyChanged(player.currentEnergy(), player.maxEnergy());

    for (Enemy* enemy : host_.hostEnemies()) {
        if (!enemy->isAlive()) continue;
        enemy->decideNextMove();
        events.onIntentChanged(*enemy);
    }

    // After the refill, so +energy/+block relics are not wiped.
    if (turn == 1) host_.triggerRelics(RelicTrigger::OnBattleStart);
    host_.triggerRelics(RelicTrigger::OnTurnStart);
    if (host_.checkBattleEnd()) return;  // a damaging relic may end the battle

    host_.context().drawCards(host_.hostRules().drawPerTurn());
    events.onTurnStarted(Side::Player, turn);
}

bool PlayerTurnState::resolveTarget(Targeting targeting, const std::optional<std::size_t>& enemyIndex,
                                    Combatant*& out) {
    out = nullptr;
    if (targeting != Targeting::SingleEnemy) return true;  // Self/AllEnemies ignore the chosen target
    const std::vector<Enemy*>& enemies = host_.hostEnemies();
    if (!enemyIndex || *enemyIndex >= enemies.size() || !enemies[*enemyIndex]->isAlive()) return false;
    out = enemies[*enemyIndex];
    return true;
}

CommandResult PlayerTurnState::handlePlayCard(const PlayCardCommand& cmd) {
    DeckManager& deck = host_.hostDeck();
    if (cmd.handIndex() >= deck.size(Pile::Hand)) return CommandResult::InvalidCard;

    Player& player = host_.hostPlayer();
    const Card& card = deck.cardAt(Pile::Hand, cmd.handIndex());
    if (card.cost() > player.currentEnergy()) return CommandResult::NotEnoughEnergy;

    Combatant* target = nullptr;
    if (!resolveTarget(card.targeting(), cmd.targetEnemy(), target)) return CommandResult::InvalidTarget;

    ICombatObserver& events = host_.events();
    player.trySpendEnergy(card.cost());  // cannot fail: checked above
    events.onEnergyChanged(player.currentEnergy(), player.maxEnergy());
    const Card* played = deck.takeFromHand(cmd.handIndex());  // in limbo: a draw effect cannot reshuffle it
    events.onHandChanged();

    played->play(player, target, host_.context());

    if (played->exhausts())
        deck.exhaust(*played);
    else
        deck.discard(*played);
    events.onHandChanged();
    events.onCardPlayed(*played);
    host_.checkBattleEnd();
    return CommandResult::Ok;
}

CommandResult PlayerTurnState::handleUsePotion(const UsePotionCommand& cmd) {
    Player& player = host_.hostPlayer();
    if (cmd.slot() >= static_cast<std::size_t>(player.potionSlots()) || !player.potionAt(cmd.slot()))
        return CommandResult::NoPotion;

    Combatant* target = nullptr;
    if (!resolveTarget(player.potionAt(cmd.slot())->targeting(), cmd.targetEnemy(), target))
        return CommandResult::InvalidTarget;

    const std::unique_ptr<Potion> potion = player.takePotion(cmd.slot());
    potion->use(player, target, host_.context());
    host_.events().onPotionUsed(*potion);
    host_.checkBattleEnd();
    return CommandResult::Ok;  // the potion is destroyed here
}

CommandResult PlayerTurnState::endTurn() {
    ICombatObserver& events = host_.events();
    Player& player = host_.hostPlayer();
    host_.hostDeck().discardHand();
    events.onHandChanged();
    player.tickStatusesEndOfTurn();
    events.onStatusesChanged(player);
    host_.requestTransition(BattlePhase::EnemyTurn);
    return CommandResult::Ok;
}

}  // namespace game::core
