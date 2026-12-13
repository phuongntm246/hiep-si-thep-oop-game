#include "game/core/Combatant.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

#include "Require.h"

namespace game::core {

Combatant::Combatant(std::string name, int maxHp, int currentHp)
    : name_(std::move(name)), maxHp_(maxHp), currentHp_(currentHp) {
    if (maxHp <= 0 || currentHp <= 0 || currentHp > maxHp)
        throw std::invalid_argument("Combatant: require 0 < currentHp <= maxHp");
}

int Combatant::strength() const {
    const StatusEffect* s = findStatus(StatusType::Strength);
    return s ? s->stacks() : 0;
}

DamageResult Combatant::takeDamage(int amount) {
    if (!isAlive()) return {0, 0, false};
    const int damage = std::max(0, amount);
    const int blocked = std::min(block_, damage);
    block_ -= blocked;
    const int hpLost = std::min(currentHp_, damage - blocked);
    currentHp_ -= hpLost;
    return {blocked, hpLost, currentHp_ == 0};
}

int Combatant::loseHp(int amount) {
    detail::requireNonNegative(amount, "Combatant::loseHp amount");
    const int lost = std::min(currentHp_, amount);
    currentHp_ -= lost;
    return lost;
}

int Combatant::heal(int amount) {
    detail::requireNonNegative(amount, "Combatant::heal amount");
    if (!isAlive()) return 0;
    const int healed = std::min(amount, maxHp_ - currentHp_);
    currentHp_ += healed;
    return healed;
}

void Combatant::addBlock(int amount) { block_ += detail::requireNonNegative(amount, "Combatant::addBlock amount"); }

void Combatant::applyStatus(std::unique_ptr<StatusEffect> status) {
    if (!status) throw std::invalid_argument("Combatant::applyStatus: null status");
    if (status->isExpired()) return;
    for (auto& existing : statuses_) {
        if (existing->type() == status->type()) {
            existing->addStacks(status->stacks());
            return;
        }
    }
    statuses_.push_back(std::move(status));
}

const StatusEffect* Combatant::findStatus(StatusType type) const {
    for (const auto& s : statuses_)
        if (s->type() == type) return s.get();
    return nullptr;
}

std::vector<const StatusEffect*> Combatant::statuses() const {
    std::vector<const StatusEffect*> view;
    view.reserve(statuses_.size());
    for (const auto& s : statuses_) view.push_back(s.get());
    return view;
}

int Combatant::flatDamageBonus() const {
    int bonus = 0;
    for (const auto& s : statuses_) bonus += s->flatDamageBonus();
    return bonus;
}

double Combatant::outgoingMultiplier() const {
    double m = 1.0;
    for (const auto& s : statuses_) m *= s->outgoingMultiplier();
    return m;
}

double Combatant::incomingMultiplier() const {
    double m = 1.0;
    for (const auto& s : statuses_) m *= s->incomingMultiplier();
    return m;
}

double Combatant::incomingMultiplierAfterOwnTurn() const {
    double m = 1.0;
    for (const auto& s : statuses_)
        if (!s->expiresAtEndOfOwnerTurn()) m *= s->incomingMultiplier();
    return m;
}

void Combatant::tickStatusesEndOfTurn() {
    for (auto& s : statuses_) s->onEndOfOwnerTurn();
    statuses_.erase(std::remove_if(statuses_.begin(), statuses_.end(), [](const auto& s) { return s->isExpired(); }),
                    statuses_.end());
}

void Combatant::startTurn() {
    clearBlock();
    onStartTurn();
}

}  // namespace game::core
