#include "game/app/BattleHUDView.h"

#include "game/core/Enemy.h"

namespace game::app {

using Kind = VisualEventQueue::Kind;

BattleHUDView::BattleHUDView(core::CombatEngine& engine) : engine_(engine) { engine_.attach(*this); }

BattleHUDView::~BattleHUDView() { engine_.detach(*this); }

void BattleHUDView::pushFor(const core::Combatant& who, Kind kind, int amount, float seconds) {
    VisualEventQueue::VisualEvent event;
    event.kind = kind;
    event.amount = amount;
    event.duration = seconds;
    for (std::size_t i = 0; i < engine_.enemyCount(); ++i) {
        if (&engine_.enemy(i) == &who) {
            event.side = core::Side::Enemy;
            event.enemyIndex = i;
        }
    }
    queue_.push(event);
}

void BattleHUDView::onHpChanged(const core::Combatant& who, int oldHp, int newHp) {
    if (newHp < oldHp) pushFor(who, Kind::Damage, oldHp - newHp, kHitSeconds);
    else if (newHp > oldHp) pushFor(who, Kind::Heal, newHp - oldHp, kShortSeconds);
}

void BattleHUDView::onBlockChanged(const core::Combatant& who, int newBlock) {
    if (newBlock > 0) pushFor(who, Kind::Block, newBlock, kShortSeconds);
}

void BattleHUDView::onStatusesChanged(const core::Combatant& who) { pushFor(who, Kind::Status, 0, kShortSeconds); }

void BattleHUDView::onTurnStarted(core::Side side, int turnNumber) {
    queue_.push({Kind::TurnStarted, side, 0, turnNumber, kBannerSeconds});
}

void BattleHUDView::onCardPlayed(const core::Card& /*card*/) {
    queue_.push({Kind::CardPlayed, core::Side::Player, 0, 0, kShortSeconds});
}

void BattleHUDView::onPotionUsed(const core::Potion& /*potion*/) {
    queue_.push({Kind::PotionUsed, core::Side::Player, 0, 0, kShortSeconds});
}

void BattleHUDView::onEnemyPhaseChanged(const core::Enemy& enemy, int phase) {
    for (std::size_t i = 0; i < engine_.enemyCount(); ++i) {
        if (&engine_.enemy(i) == &enemy) phases_[i] = phase;
    }
    pushFor(enemy, Kind::BossPhase, phase, kBannerSeconds);
}

int BattleHUDView::enemyPhase(std::size_t enemyIndex) const {
    const auto it = phases_.find(enemyIndex);
    return it == phases_.end() ? 1 : it->second;
}

void BattleHUDView::onEnemyDefeated(const core::Enemy& enemy) { pushFor(enemy, Kind::EnemyDefeated, 0, kHitSeconds); }

void BattleHUDView::onBattleEnded(core::BattleOutcome outcome) {
    ended_ = outcome;
    queue_.push({Kind::BattleEnded, core::Side::Player, 0, 0, kBannerSeconds});
}

}  // namespace game::app
