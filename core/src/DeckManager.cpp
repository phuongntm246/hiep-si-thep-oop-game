#include "game/core/DeckManager.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

#include "game/core/IRandom.h"

namespace game::core {

DeckManager::DeckManager(std::vector<Card*> masterDeck, IRandom& rng, int maxHandSize)
    : master_(std::move(masterDeck)), rng_(rng), maxHandSize_(maxHandSize) {
    if (std::find(master_.begin(), master_.end(), nullptr) != master_.end())
        throw std::invalid_argument("DeckManager: null card in master deck");
    if (maxHandSize_ < 1) throw std::invalid_argument("DeckManager: maxHandSize must be >= 1");
}

void DeckManager::startBattle() {
    draw_ = master_;
    hand_.clear();
    discard_.clear();
    exhaust_.clear();
    shuffle(draw_, rng_);
}

DrawResult DeckManager::draw(int n) {
    if (n < 0) throw std::invalid_argument("DeckManager::draw: n < 0");
    int drawn = 0;
    bool reshuffled = false;
    for (int i = 0; i < n; ++i) {
        if (hand_.size() >= static_cast<std::size_t>(maxHandSize_)) break;
        if (draw_.empty()) {
            if (discard_.empty()) break;
            draw_.swap(discard_);
            shuffle(draw_, rng_);
            reshuffled = true;
        }
        hand_.push_back(draw_.back());
        draw_.pop_back();
        ++drawn;
    }
    return {drawn, reshuffled};
}

Card* DeckManager::takeFromHand(std::size_t index) {
    if (index >= hand_.size()) return nullptr;
    Card* card = hand_[index];
    hand_.erase(hand_.begin() + static_cast<std::ptrdiff_t>(index));
    return card;
}

void DeckManager::discard(Card& card) { discard_.push_back(&card); }

void DeckManager::exhaust(Card& card) { exhaust_.push_back(&card); }

void DeckManager::discardHand() {
    discard_.insert(discard_.end(), hand_.begin(), hand_.end());
    hand_.clear();
}

const std::vector<Card*>& DeckManager::pile(Pile which) const {
    switch (which) {
        case Pile::Draw: return draw_;
        case Pile::Hand: return hand_;
        case Pile::Discard: return discard_;
        case Pile::Exhaust: return exhaust_;
    }
    throw std::invalid_argument("DeckManager: unknown pile");
}

std::size_t DeckManager::size(Pile which) const { return pile(which).size(); }

const Card& DeckManager::cardAt(Pile which, std::size_t index) const { return *pile(which).at(index); }

std::vector<const Card*> DeckManager::cards(Pile which) const {
    const std::vector<Card*>& source = pile(which);
    return std::vector<const Card*>(source.begin(), source.end());
}

void DeckManager::shuffle(std::vector<Card*>& cards, IRandom& rng) {
    for (std::size_t i = cards.size(); i > 1; --i) {
        const std::size_t last = i - 1;
        const int j = rng.nextInt(0, static_cast<int>(last));
        std::swap(cards[last], cards[static_cast<std::size_t>(j)]);
    }
}

}  // namespace game::core
