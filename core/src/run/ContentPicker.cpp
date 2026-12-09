#include "ContentPicker.h"

#include <array>
#include <map>

namespace game::core::detail {

namespace {

constexpr std::array<Rarity, 3> kRolledRarities{Rarity::Common, Rarity::Uncommon, Rarity::Rare};
constexpr std::array<Rarity, 3> kFallbackOrder{Rarity::Rare, Rarity::Uncommon, Rarity::Common};

Rarity rollRarity(const RarityWeights& weights, IRandom& rng) {
    int roll = rng.nextInt(1, weights.total());
    for (const Rarity rarity : kRolledRarities) {
        roll -= weights.weight(rarity);
        if (roll <= 0) return rarity;
    }
    return Rarity::Rare;  // unreachable: the weights sum to total()
}

}  // namespace

std::vector<std::string> pickCards(const IContentCatalog& catalog, int count, int guaranteedRare,
                                   const RarityWeights& weights, IRandom& rng) {
    std::map<Rarity, std::vector<std::string>> pools;
    for (const CardDefinition* card : catalog.cards())
        if (card->rarity() != Rarity::Basic) pools[card->rarity()].push_back(card->id());

    std::vector<std::string> picked;
    for (int slot = 0; slot < count; ++slot) {
        Rarity rarity = slot < guaranteedRare ? Rarity::Rare : rollRarity(weights, rng);
        if (pools[rarity].empty()) {
            for (const Rarity fallback : kFallbackOrder) {
                if (!pools[fallback].empty()) {
                    rarity = fallback;
                    break;
                }
            }
        }
        if (pools[rarity].empty()) break;  // every pool exhausted
        picked.push_back(takeRandom(pools[rarity], rng));
    }
    return picked;
}

std::vector<const RelicDefinition*> unownedRelics(const IContentCatalog& catalog, const Player& player) {
    std::vector<const RelicDefinition*> result;
    for (const RelicDefinition* relic : catalog.relics())
        if (!player.hasRelic(relic->id())) result.push_back(relic);
    return result;
}

}  // namespace game::core::detail
