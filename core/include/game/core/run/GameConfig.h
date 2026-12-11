#pragma once

#include <map>
#include <set>
#include <string>
#include <vector>

#include "game/core/CombatRules.h"
#include "game/core/Types.h"
#include "game/core/run/ItemDefinitions.h"
#include "game/core/run/NodeType.h"

namespace game::core {

// "count copies of cardId" in the starting deck. Invariants: id non-empty, count >= 1.
class CardCount final {
public:
    CardCount(std::string cardId, int count);
    const std::string& cardId() const noexcept { return cardId_; }
    int count() const noexcept { return count_; }

private:
    std::string cardId_;
    int count_;
};

// Starting state of a new run (spec §5.1 Player row + config proposals).
class PlayerStart final {
public:
    PlayerStart(std::string name, int maxHp, int maxEnergy, int gold, int potionSlots, std::vector<CardCount> deck,
                std::vector<std::string> relicIds, std::vector<std::string> potionIds);

    const std::string& name() const noexcept { return name_; }
    int maxHp() const noexcept { return maxHp_; }
    int maxEnergy() const noexcept { return maxEnergy_; }
    int gold() const noexcept { return gold_; }
    int potionSlots() const noexcept { return potionSlots_; }
    const std::vector<CardCount>& deck() const noexcept { return deck_; }
    const std::vector<std::string>& relicIds() const noexcept { return relicIds_; }
    const std::vector<std::string>& potionIds() const noexcept { return potionIds_; }

private:
    std::string name_;
    int maxHp_;
    int maxEnergy_;
    int gold_;
    int potionSlots_;
    std::vector<CardCount> deck_;
    std::vector<std::string> relicIds_;
    std::vector<std::string> potionIds_;
};

// Inclusive gold interval. Invariant: 0 <= min <= max.
class GoldRange final {
public:
    GoldRange(int min, int max);
    int min() const noexcept { return min_; }
    int max() const noexcept { return max_; }

private:
    int min_;
    int max_;
};

// Relative chance of each non-basic rarity. Invariant: every weight >= 0.
class RarityWeights final {
public:
    RarityWeights(int common, int uncommon, int rare);
    int weight(Rarity rarity) const noexcept;  // Basic -> 0
    int total() const noexcept { return common_ + uncommon_ + rare_; }

private:
    int common_;
    int uncommon_;
    int rare_;
};

// What winning one kind of combat node pays (UC06). A relic drops only if relicTiers is non-empty, and only
// of those tiers (config keeps starter relics treasure-only). Invariants: 0 <= guaranteedRare <= cardCount;
// weights.total() > 0 when cardCount > guaranteedRare.
class RewardRule final {
public:
    RewardRule(GoldRange gold, int cardCount, RarityWeights weights, int guaranteedRare, std::set<RelicTier> relicTiers);

    const GoldRange& gold() const noexcept { return gold_; }
    int cardCount() const noexcept { return cardCount_; }
    const RarityWeights& weights() const noexcept { return weights_; }
    int guaranteedRare() const noexcept { return guaranteedRare_; }
    bool relic() const noexcept { return !relicTiers_.empty(); }
    bool dropsRelicTier(RelicTier tier) const { return relicTiers_.count(tier) != 0; }

private:
    GoldRange gold_;
    int cardCount_;
    RarityWeights weights_;
    int guaranteedRare_;
    std::set<RelicTier> relicTiers_;
};

// Prices and limits of the shop (UC08). Invariants: prices >= 0, minDeckSize >= 1, cardWeights.total() > 0,
// and Common/Uncommon/Rare cards all priced (a slot whose rolled rarity is sold out falls back to another one).
class ShopRules final {
public:
    ShopRules(std::map<Rarity, int> cardPrices, std::map<Rarity, int> potionPrices, std::map<RelicTier, int> relicPrices,
              RarityWeights cardWeights, int removalPrice, int minDeckSize);

    int cardPrice(Rarity rarity) const;       // throws std::out_of_range if the rarity has no price
    int potionPrice(Rarity rarity) const;     // throws std::out_of_range
    int relicPrice(RelicTier tier) const;     // throws std::out_of_range
    bool sellsCardRarity(Rarity rarity) const { return cardPrices_.count(rarity) != 0; }
    bool sellsPotionRarity(Rarity rarity) const { return potionPrices_.count(rarity) != 0; }
    bool sellsRelicTier(RelicTier tier) const { return relicPrices_.count(tier) != 0; }
    const RarityWeights& cardWeights() const noexcept { return cardWeights_; }
    int removalPrice() const noexcept { return removalPrice_; }
    int minDeckSize() const noexcept { return minDeckSize_; }

private:
    std::map<Rarity, int> cardPrices_;
    std::map<Rarity, int> potionPrices_;
    std::map<RelicTier, int> relicPrices_;
    RarityWeights cardWeights_;
    int removalPrice_;
    int minDeckSize_;
};

// F1.3.2 score weights. Invariant: all >= 0.
class ScoreRules final {
public:
    ScoreRules(int perFloor, int perEnemy, int perElite, int bossBonus);
    int perFloor() const noexcept { return perFloor_; }
    int perEnemy() const noexcept { return perEnemy_; }
    int perElite() const noexcept { return perElite_; }
    int bossBonus() const noexcept { return bossBonus_; }

private:
    int perFloor_;
    int perEnemy_;
    int perElite_;
    int bossBonus_;
};

// Every rule number of the game (config.json), so no game number is hidden in code (spec §5.3).
// Invariants: a reward rule exists for each combat NodeType; 0 <= restHealPercent <= 100; maxCardCost >= 0.
class GameConfig final {
public:
    GameConfig(PlayerStart player, CombatRules combat, int maxCardCost, std::map<NodeType, RewardRule> rewards,
               ShopRules shop, int restHealPercent, ScoreRules score);

    const PlayerStart& player() const noexcept { return player_; }
    const CombatRules& combat() const noexcept { return combat_; }
    int maxCardCost() const noexcept { return maxCardCost_; }
    const RewardRule& reward(NodeType type) const;  // throws std::out_of_range for non-combat nodes
    const ShopRules& shop() const noexcept { return shop_; }
    int restHealPercent() const noexcept { return restHealPercent_; }
    const ScoreRules& score() const noexcept { return score_; }

private:
    PlayerStart player_;
    CombatRules combat_;
    int maxCardCost_;
    std::map<NodeType, RewardRule> rewards_;
    ShopRules shop_;
    int restHealPercent_;
    ScoreRules score_;
};

}  // namespace game::core
