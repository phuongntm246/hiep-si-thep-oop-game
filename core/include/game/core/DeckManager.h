#pragma once

#include <cstddef>
#include <vector>

namespace game::core {

class Card;
class IRandom;

enum class Pile { Draw, Hand, Discard, Exhaust };

// Result of a draw request.
class DrawResult final {
public:
    constexpr DrawResult(int drawn, bool reshuffled) noexcept : drawn_(drawn), reshuffled_(reshuffled) {}
    constexpr int drawn() const noexcept { return drawn_; }
    constexpr bool reshuffled() const noexcept { return reshuffled_; }

private:
    int drawn_;
    bool reshuffled_;
};

// Battle-local card piles (SRP: card movement + Fisher-Yates). Holds non-owning pointers; Player owns the Cards.
class DeckManager final {
public:
    DeckManager(std::vector<Card*> masterDeck, IRandom& rng, int maxHandSize);

    void startBattle();         // draw = shuffled copy of master; other piles cleared
    DrawResult draw(int n);     // stops at the hand limit or when draw and discard are both empty
    Card* takeFromHand(std::size_t index);  // removes it ("limbo" while it resolves); nullptr if out of range
    void discard(Card& card);
    void exhaust(Card& card);
    void discardHand();

    std::size_t size(Pile pile) const;
    const Card& cardAt(Pile pile, std::size_t index) const;
    std::vector<const Card*> cards(Pile pile) const;
    std::size_t masterSize() const noexcept { return master_.size(); }

    static void shuffle(std::vector<Card*>& cards, IRandom& rng);  // Fisher-Yates

private:
    const std::vector<Card*>& pile(Pile which) const;

    std::vector<Card*> master_;
    std::vector<Card*> draw_;
    std::vector<Card*> hand_;
    std::vector<Card*> discard_;
    std::vector<Card*> exhaust_;
    IRandom& rng_;  // association: must outlive the DeckManager
    int maxHandSize_;
};

}  // namespace game::core
