#pragma once

#include "game/core/Types.h"

namespace game::core {

class Card;
class Combatant;
class Enemy;
class Potion;

// Observer: the HUD subscribes to battle events. Empty defaults let an observer override only what it needs (ISP).
// Observers are non-owning; detach before destruction.
class ICombatObserver {
public:
    virtual ~ICombatObserver() = default;
    virtual void onHpChanged(const Combatant& /*who*/, int /*oldHp*/, int /*newHp*/) {}
    virtual void onBlockChanged(const Combatant& /*who*/, int /*newBlock*/) {}
    virtual void onStatusesChanged(const Combatant& /*who*/) {}
    virtual void onEnergyChanged(int /*current*/, int /*max*/) {}
    virtual void onTurnStarted(Side /*side*/, int /*turnNumber*/) {}
    virtual void onHandChanged() {}  // any pile change; read counts through engine.deck()
    virtual void onDeckReshuffled() {}
    virtual void onCardPlayed(const Card& /*card*/) {}
    virtual void onPotionUsed(const Potion& /*potion*/) {}  // the Potion is alive during this call
    virtual void onIntentChanged(const Enemy& /*enemy*/) {}
    virtual void onEnemyPhaseChanged(const Enemy& /*enemy*/, int /*phase*/) {}
    virtual void onEnemyDefeated(const Enemy& /*enemy*/) {}
    virtual void onCommandRejected(CommandResult /*reason*/) {}
    virtual void onBattleEnded(BattleOutcome /*outcome*/) {}
};

}  // namespace game::core
