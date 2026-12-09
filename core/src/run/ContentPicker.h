#pragma once

// Internal random-selection helpers shared by the reward, shop and treasure services (DRY; not public API).

#include <cstddef>
#include <string>
#include <vector>

#include "game/core/IRandom.h"
#include "game/core/Player.h"
#include "game/core/run/GameConfig.h"
#include "game/core/run/IContentCatalog.h"

namespace game::core::detail {

// Removes and returns a uniformly chosen element.
template <class T>
T takeRandom(std::vector<T>& pool, IRandom& rng) {
    const auto pick = static_cast<std::size_t>(rng.nextInt(0, static_cast<int>(pool.size()) - 1));
    T chosen = pool[pick];
    pool.erase(pool.begin() + static_cast<std::ptrdiff_t>(pick));
    return chosen;
}

// Up to `count` distinct elements, uniformly, in pick order.
template <class T>
std::vector<T> pickDistinct(std::vector<T> pool, int count, IRandom& rng) {
    std::vector<T> picked;
    while (static_cast<int>(picked.size()) < count && !pool.empty()) picked.push_back(takeRandom(pool, rng));
    return picked;
}

// Up to `count` distinct non-basic card ids: the first `guaranteedRare` slots are Rare, the others roll a
// rarity by weight. A slot whose rarity has nothing left falls back to Rare, then Uncommon, then Common.
std::vector<std::string> pickCards(const IContentCatalog& catalog, int count, int guaranteedRare,
                                   const RarityWeights& weights, IRandom& rng);

// Relics the player does not own, in catalog order.
std::vector<const RelicDefinition*> unownedRelics(const IContentCatalog& catalog, const Player& player);

}  // namespace game::core::detail
