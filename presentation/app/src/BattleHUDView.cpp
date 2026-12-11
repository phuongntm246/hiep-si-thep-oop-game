#include "game/app/BattleHUDView.h"

#include "game/core/Enemy.h"
#include "game/core/Player.h"
#include "game/core/StatusEffect.h"

#include <utility>

namespace game::app {

using Kind = VisualEventQueue::Kind;
using StatusChip = VisualEventQueue::StatusChip;

BattleHUDView::BattleHUDView(core::CombatEngine& engine) : engine_(engine) {
    lastBlock_[&engine_.player()] = engine_.player().block();
    lastStatuses_[&engine_.player()] = snapshot(engine_.player());
    for (std::size_t i = 0; i < engine_.enemyCount(); ++i) {
        lastBlock_[&engine_.enemy(i)] = engine_.enemy(i).block();
        lastStatuses_[&engine_.enemy(i)] = snapshot(engine_.enemy(i));
    }
    engine_.attach(*this);
}

BattleHUDView::~BattleHUDView() { engine_.detach(*this); }

VisualEventQueue::VisualEvent BattleHUDView::event(Kind kind, core::Side side, int amount, float seconds) {
    VisualEventQueue::VisualEvent result;
    result.kind = kind;
    result.side = side;
    result.amount = amount;
    result.duration = seconds;
    return result;
}

std::vector<StatusChip> BattleHUDView::snapshot(const core::Combatant& who) {
    std::vector<StatusChip> chips;
    for (const core::StatusEffect* status : who.statuses()) chips.push_back({status->type(), status->stacks()});
    return chips;
}

VisualEventQueue::VisualEvent BattleHUDView::eventFor(const core::Combatant& who, Kind kind, int amount,
                                                      float seconds) const {
    VisualEventQueue::VisualEvent result = event(kind, core::Side::Player, amount, seconds);
    for (std::size_t i = 0; i < engine_.enemyCount(); ++i) {
        if (&engine_.enemy(i) == &who) {
            result.side = core::Side::Enemy;
            result.enemyIndex = i;
        }
    }
    return result;
}

const core::Combatant& BattleHUDView::combatant(core::Side side, std::size_t enemyIndex) const {
    if (side == core::Side::Player) return engine_.player();
    return engine_.enemy(enemyIndex);
}

void BattleHUDView::onHpChanged(const core::Combatant& who, int oldHp, int newHp) {
    if (newHp < oldHp) queue_.push(eventFor(who, Kind::Damage, oldHp - newHp, kHitSeconds));
    else if (newHp > oldHp) queue_.push(eventFor(who, Kind::Heal, newHp - oldHp, kShortSeconds));
}

void BattleHUDView::onBlockChanged(const core::Combatant& who, int newBlock) {
    int& last = lastBlock_[&who];
    if (newBlock == last) return;
    // A gain animates ("Giáp N"); a loss (absorbed hit, turn start) is a zero-length marker that only moves the chip.
    VisualEventQueue::VisualEvent change = eventFor(who, Kind::Block, newBlock, newBlock > last ? kShortSeconds : 0.0f);
    change.blockBefore = last;
    last = newBlock;
    queue_.push(change);
}

void BattleHUDView::onStatusesChanged(const core::Combatant& who) {
    std::vector<StatusChip>& last = lastStatuses_[&who];
    VisualEventQueue::VisualEvent change = eventFor(who, Kind::Status, 0, kShortSeconds);
    change.statusesBefore = std::move(last);
    last = snapshot(who);
    queue_.push(change);
}

int BattleHUDView::shownBlock(core::Side side, std::size_t enemyIndex) const {
    const VisualEventQueue::VisualEvent* pending = queue_.firstPending(Kind::Block, side, enemyIndex);
    return pending != nullptr ? pending->blockBefore : combatant(side, enemyIndex).block();
}

std::vector<StatusChip> BattleHUDView::shownStatuses(core::Side side, std::size_t enemyIndex) const {
    const VisualEventQueue::VisualEvent* pending = queue_.firstPending(Kind::Status, side, enemyIndex);
    return pending != nullptr ? pending->statusesBefore : snapshot(combatant(side, enemyIndex));
}

void BattleHUDView::onTurnStarted(core::Side side, int turnNumber) {
    queue_.push(event(Kind::TurnStarted, side, turnNumber, kBannerSeconds));
}

void BattleHUDView::onDeckReshuffled() {
    queue_.push(event(Kind::DeckReshuffled, core::Side::Player, 0, kToastSeconds));
}

void BattleHUDView::onCardPlayed(const core::Card& /*card*/) {
    queue_.push(event(Kind::CardPlayed, core::Side::Player, 0, kShortSeconds));
}

void BattleHUDView::onPotionUsed(const core::Potion& /*potion*/) {
    queue_.push(event(Kind::PotionUsed, core::Side::Player, 0, kShortSeconds));
}

void BattleHUDView::onEnemyPhaseChanged(const core::Enemy& enemy, int phase) {
    for (std::size_t i = 0; i < engine_.enemyCount(); ++i) {
        if (&engine_.enemy(i) == &enemy) phases_[i] = phase;
    }
    queue_.push(eventFor(enemy, Kind::BossPhase, phase, kBannerSeconds));
}

int BattleHUDView::enemyPhase(std::size_t enemyIndex) const {
    const auto it = phases_.find(enemyIndex);
    return it == phases_.end() ? 1 : it->second;
}

void BattleHUDView::onEnemyDefeated(const core::Enemy& enemy) {
    queue_.push(eventFor(enemy, Kind::EnemyDefeated, 0, kHitSeconds));
}

void BattleHUDView::onBattleEnded(core::BattleOutcome outcome) {
    ended_ = outcome;
    queue_.push(event(Kind::BattleEnded, core::Side::Player, 0, kBannerSeconds));
}

}  // namespace game::app
