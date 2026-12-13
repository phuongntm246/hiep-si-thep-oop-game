#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

#include "game/core/Card.h"
#include "game/core/Combatant.h"
#include "game/core/Potion.h"
#include "game/core/Relic.h"

namespace game::core {

// Concrete Combatant controlled by the user. Owns (composition) its master deck, relics and potion slots.
class Player final : public Combatant {
public:
    Player(std::string name, int maxHp, int currentHp, int maxEnergy, int gold, int potionSlots);

    int currentEnergy() const noexcept { return energy_; }
    int maxEnergy() const noexcept { return maxEnergy_; }
    bool trySpendEnergy(int cost);  // false (and no change) if not enough
    void gainEnergy(int n);         // may exceed max until the next refill
    void refillEnergy() noexcept { energy_ = maxEnergy_; }

    int gold() const noexcept { return gold_; }
    void addGold(int n);
    bool trySpendGold(int n);  // false (and no change) if not enough

    void addCard(std::unique_ptr<Card> card);
    std::unique_ptr<Card> removeCard(std::size_t index);
    std::size_t deckSize() const noexcept { return deck_.size(); }
    Card& cardAt(std::size_t index);
    const Card& cardAt(std::size_t index) const;
    std::vector<const Card*> masterDeckView() const;  // non-owning, read-only; handed to DeckManager

    void addRelic(std::unique_ptr<Relic> relic);
    bool hasRelic(const std::string& id) const;
    std::size_t relicCount() const noexcept { return relics_.size(); }
    const Relic& relicAt(std::size_t index) const;

    bool addPotion(std::unique_ptr<Potion> potion);  // fills the first empty slot; false if all full
    bool addPotionAt(std::size_t slot, std::unique_ptr<Potion> potion);  // false if no such slot or it is taken
    int potionSlots() const noexcept { return static_cast<int>(potions_.size()); }
    const Potion* potionAt(std::size_t slot) const;     // nullptr = empty slot
    std::unique_ptr<Potion> takePotion(std::size_t slot);  // empties the slot; nullptr if it was empty

    void resetCombatState();  // battle start/end: no Block, no statuses, energy = max

protected:
    void onStartTurn() override { refillEnergy(); }

private:
    int maxEnergy_;
    int energy_;
    int gold_;
    std::vector<std::unique_ptr<Card>> deck_;       // composition
    std::vector<std::unique_ptr<Relic>> relics_;    // composition
    std::vector<std::unique_ptr<Potion>> potions_;  // composition; size == slots, nullptr = empty
};

}  // namespace game::core
