#include "game/core/Player.h"

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <utility>

#include "Require.h"

namespace game::core {

Player::Player(std::string name, int maxHp, int currentHp, int maxEnergy, int gold, int potionSlots)
    : Combatant(std::move(name), maxHp, currentHp),
      maxEnergy_(detail::requireNonNegative(maxEnergy, "Player maxEnergy")),
      energy_(maxEnergy),
      gold_(detail::requireNonNegative(gold, "Player gold")) {
    potions_.resize(static_cast<std::size_t>(detail::requireNonNegative(potionSlots, "Player potionSlots")));
}

bool Player::trySpendEnergy(int cost) {
    detail::requireNonNegative(cost, "Player::trySpendEnergy cost");
    if (cost > energy_) return false;
    energy_ -= cost;
    return true;
}

void Player::gainEnergy(int n) { energy_ += detail::requireNonNegative(n, "Player::gainEnergy n"); }

void Player::addGold(int n) { gold_ += detail::requireNonNegative(n, "Player::addGold n"); }

bool Player::trySpendGold(int n) {
    detail::requireNonNegative(n, "Player::trySpendGold n");
    if (n > gold_) return false;
    gold_ -= n;
    return true;
}

void Player::addCard(std::unique_ptr<Card> card) {
    if (!card) throw std::invalid_argument("Player::addCard: null card");
    deck_.push_back(std::move(card));
}

std::unique_ptr<Card> Player::removeCard(std::size_t index) {
    if (index >= deck_.size()) throw std::out_of_range("Player::removeCard: index out of range");
    std::unique_ptr<Card> removed = std::move(deck_[index]);
    deck_.erase(deck_.begin() + static_cast<std::ptrdiff_t>(index));
    return removed;
}

Card& Player::cardAt(std::size_t index) { return *deck_.at(index); }

const Card& Player::cardAt(std::size_t index) const { return *deck_.at(index); }

std::vector<const Card*> Player::masterDeckView() const {
    std::vector<const Card*> view;
    view.reserve(deck_.size());
    for (const auto& card : deck_) view.push_back(card.get());
    return view;
}

void Player::addRelic(std::unique_ptr<Relic> relic) {
    if (!relic) throw std::invalid_argument("Player::addRelic: null relic");
    relics_.push_back(std::move(relic));
}

bool Player::hasRelic(const std::string& id) const {
    return std::any_of(relics_.begin(), relics_.end(), [&id](const auto& r) { return r->id() == id; });
}

const Relic& Player::relicAt(std::size_t index) const { return *relics_.at(index); }

bool Player::addPotion(std::unique_ptr<Potion> potion) {
    if (!potion) throw std::invalid_argument("Player::addPotion: null potion");
    for (auto& slot : potions_) {
        if (!slot) {
            slot = std::move(potion);
            return true;
        }
    }
    return false;
}

bool Player::addPotionAt(std::size_t slot, std::unique_ptr<Potion> potion) {
    if (!potion) throw std::invalid_argument("Player::addPotionAt: null potion");
    if (slot >= potions_.size() || potions_[slot]) return false;
    potions_[slot] = std::move(potion);
    return true;
}

const Potion* Player::potionAt(std::size_t slot) const { return potions_.at(slot).get(); }

std::unique_ptr<Potion> Player::takePotion(std::size_t slot) { return std::move(potions_.at(slot)); }

void Player::resetCombatState() {
    clearBlock();
    clearStatuses();
    refillEnergy();
}

}  // namespace game::core
