#include <algorithm>
#include <stdexcept>
#include <string>
#include <utility>

#include "../Require.h"
#include "game/core/run/CardDefinition.h"
#include "game/core/run/EffectSpec.h"
#include "game/core/run/GameConfig.h"
#include "game/core/run/IContentCatalog.h"
#include "game/core/run/ItemDefinitions.h"
#include "game/core/run/StageDefinition.h"

namespace game::core {

namespace {

std::string requireText(std::string text, const char* what) {
    if (text.empty()) throw std::invalid_argument(std::string(what) + " must not be empty");
    return text;
}

template <class T>
std::vector<T> requireSome(std::vector<T> items, const char* what) {
    if (items.empty()) throw std::invalid_argument(std::string(what) + " must not be empty");
    return items;
}

template <class Map>
void requirePrices(const Map& prices, const char* what) {
    for (const auto& entry : prices) detail::requireNonNegative(entry.second, what);
}

template <class Map, class Key>
int priceOf(const Map& prices, Key key, const char* what) {
    const auto it = prices.find(key);
    if (it == prices.end()) throw std::out_of_range(std::string(what) + ": no price for this kind");
    return it->second;
}

}  // namespace

EffectSpec::EffectSpec(std::string type, int value, int times, EffectTarget target)
    : type_(requireText(std::move(type), "EffectSpec type")),
      value_(detail::requireNonNegative(value, "EffectSpec value")),
      times_(detail::requirePositive(times, "EffectSpec times")),
      target_(target) {}

CardVersionDefinition::CardVersionDefinition(int cost, bool exhaust, std::string description,
                                             std::vector<EffectSpec> effects)
    : cost_(detail::requireNonNegative(cost, "Card cost")),
      exhaust_(exhaust),
      description_(std::move(description)),
      effects_(requireSome(std::move(effects), "Card effects")) {}

CardDefinition::CardDefinition(std::string id, std::string title, CardType type, Rarity rarity, Targeting targeting,
                               CardVersionDefinition base, CardVersionDefinition upgraded)
    : id_(requireText(std::move(id), "Card id")),
      title_(requireText(std::move(title), "Card title")),
      type_(type),
      rarity_(rarity),
      targeting_(targeting),
      base_(std::move(base)),
      upgraded_(std::move(upgraded)) {}

RelicDefinition::RelicDefinition(std::string id, std::string name, std::string description, RelicTier tier,
                                 RelicTrigger trigger, std::vector<EffectSpec> effects)
    : id_(requireText(std::move(id), "Relic id")),
      name_(requireText(std::move(name), "Relic name")),
      description_(std::move(description)),
      tier_(tier),
      trigger_(trigger),
      effects_(requireSome(std::move(effects), "Relic effects")) {}

PotionDefinition::PotionDefinition(std::string id, std::string name, std::string description, Rarity rarity,
                                   Targeting targeting, std::vector<EffectSpec> effects)
    : id_(requireText(std::move(id), "Potion id")),
      name_(requireText(std::move(name), "Potion name")),
      description_(std::move(description)),
      rarity_(rarity),
      targeting_(targeting),
      effects_(requireSome(std::move(effects), "Potion effects")) {}

ShopLayout::ShopLayout(int cards, int potions, int relics, bool cardRemoval)
    : cards_(detail::requireNonNegative(cards, "Shop cards")),
      potions_(detail::requireNonNegative(potions, "Shop potions")),
      relics_(detail::requireNonNegative(relics, "Shop relics")),
      cardRemoval_(cardRemoval) {}

EventOptionSpec EventOptionSpec::gold(int amount, std::string label) {
    return EventOptionSpec(EventOptionKind::Gold, detail::requireNonNegative(amount, "Event gold"), RelicTier::Starter,
                           requireText(std::move(label), "Event option label"));
}

EventOptionSpec EventOptionSpec::randomRelic(RelicTier tier, std::string label) {
    return EventOptionSpec(EventOptionKind::RandomRelic, 0, tier, requireText(std::move(label), "Event option label"));
}

StageDefinition::StageDefinition(int index, NodeType type, std::string title, std::vector<std::string> enemyIds,
                                 std::optional<ShopLayout> shop, std::vector<EventOptionSpec> eventOptions)
    : index_(detail::requirePositive(index, "Stage index")),
      type_(type),
      title_(requireText(std::move(title), "Stage title")),
      enemyIds_(std::move(enemyIds)),
      shop_(std::move(shop)),
      eventOptions_(std::move(eventOptions)) {
    if (isCombat(type_) == enemyIds_.empty())
        throw std::invalid_argument("Stage enemies: required for combat nodes and forbidden otherwise");
    if ((type_ == NodeType::Shop) != shop_.has_value())
        throw std::invalid_argument("Stage shop: required for Shop nodes and forbidden otherwise");
    if ((type_ == NodeType::EventTreasure) == eventOptions_.empty())
        throw std::invalid_argument("Stage event: options required for EventTreasure nodes and forbidden otherwise");
    // A relic option disappears once the player owns every relic of its tier; the chest must still offer something.
    if (type_ == NodeType::EventTreasure &&
        std::none_of(eventOptions_.begin(), eventOptions_.end(),
                     [](const EventOptionSpec& option) { return option.kind() == EventOptionKind::Gold; }))
        throw std::invalid_argument("Stage event: needs at least one gold option (relic options can run out)");
}

const ShopLayout& StageDefinition::shop() const {
    if (!shop_) throw std::logic_error("StageDefinition::shop: not a Shop node");
    return *shop_;
}

CardCount::CardCount(std::string cardId, int count)
    : cardId_(requireText(std::move(cardId), "Starting deck card id")),
      count_(detail::requirePositive(count, "Starting deck count")) {}

PlayerStart::PlayerStart(std::string name, int maxHp, int maxEnergy, int gold, int potionSlots,
                         std::vector<CardCount> deck, std::vector<std::string> relicIds,
                         std::vector<std::string> potionIds)
    : name_(requireText(std::move(name), "Player name")),
      maxHp_(detail::requirePositive(maxHp, "Player maxHp")),
      maxEnergy_(detail::requirePositive(maxEnergy, "Player maxEnergy")),
      gold_(detail::requireNonNegative(gold, "Player gold")),
      potionSlots_(detail::requireNonNegative(potionSlots, "Player potionSlots")),
      deck_(requireSome(std::move(deck), "Starting deck")),
      relicIds_(std::move(relicIds)),
      potionIds_(std::move(potionIds)) {
    if (potionIds_.size() > static_cast<std::size_t>(potionSlots_))
        throw std::invalid_argument("Starting potions exceed potionSlots");
}

GoldRange::GoldRange(int min, int max)
    : min_(detail::requireNonNegative(min, "Gold min")), max_(detail::requireNonNegative(max, "Gold max")) {
    if (min_ > max_) throw std::invalid_argument("Gold min must be <= max");
}

RarityWeights::RarityWeights(int common, int uncommon, int rare)
    : common_(detail::requireNonNegative(common, "Weight common")),
      uncommon_(detail::requireNonNegative(uncommon, "Weight uncommon")),
      rare_(detail::requireNonNegative(rare, "Weight rare")) {}

int RarityWeights::weight(Rarity rarity) const noexcept {
    switch (rarity) {
        case Rarity::Basic: return 0;
        case Rarity::Common: return common_;
        case Rarity::Uncommon: return uncommon_;
        case Rarity::Rare: return rare_;
    }
    return 0;
}

RewardRule::RewardRule(GoldRange gold, int cardCount, RarityWeights weights, int guaranteedRare,
                       std::set<RelicTier> relicTiers)
    : gold_(gold),
      cardCount_(detail::requireNonNegative(cardCount, "Reward card count")),
      weights_(weights),
      guaranteedRare_(detail::requireNonNegative(guaranteedRare, "Reward guaranteedRare")),
      relicTiers_(std::move(relicTiers)) {
    if (guaranteedRare_ > cardCount_) throw std::invalid_argument("Reward guaranteedRare must be <= count");
    if (cardCount_ > guaranteedRare_ && weights_.total() == 0)
        throw std::invalid_argument("Reward weights must not all be 0 when cards are rolled");
}

ShopRules::ShopRules(std::map<Rarity, int> cardPrices, std::map<Rarity, int> potionPrices,
                     std::map<RelicTier, int> relicPrices, RarityWeights cardWeights, int removalPrice, int minDeckSize)
    : cardPrices_(std::move(cardPrices)),
      potionPrices_(std::move(potionPrices)),
      relicPrices_(std::move(relicPrices)),
      cardWeights_(cardWeights),
      removalPrice_(detail::requireNonNegative(removalPrice, "Shop removalPrice")),
      minDeckSize_(detail::requirePositive(minDeckSize, "Shop minDeckSize")) {
    requirePrices(cardPrices_, "Shop card price");
    requirePrices(potionPrices_, "Shop potion price");
    requirePrices(relicPrices_, "Shop relic price");
    // Same rule as RewardRule: the card roll needs a non-zero total. Every rolled rarity needs a price because a
    // sold-out rarity falls back to any other one, so a bad config fails here at load, not on entering a shop.
    if (cardWeights_.total() == 0) throw std::invalid_argument("Shop card weights must not all be 0");
    for (const Rarity rarity : {Rarity::Common, Rarity::Uncommon, Rarity::Rare})
        if (!sellsCardRarity(rarity)) throw std::invalid_argument("Shop card prices need common, uncommon and rare");
}

int ShopRules::cardPrice(Rarity rarity) const { return priceOf(cardPrices_, rarity, "ShopRules::cardPrice"); }
int ShopRules::potionPrice(Rarity rarity) const { return priceOf(potionPrices_, rarity, "ShopRules::potionPrice"); }
int ShopRules::relicPrice(RelicTier tier) const { return priceOf(relicPrices_, tier, "ShopRules::relicPrice"); }

ScoreRules::ScoreRules(int perFloor, int perEnemy, int perElite, int bossBonus)
    : perFloor_(detail::requireNonNegative(perFloor, "Score perFloor")),
      perEnemy_(detail::requireNonNegative(perEnemy, "Score perEnemy")),
      perElite_(detail::requireNonNegative(perElite, "Score perElite")),
      bossBonus_(detail::requireNonNegative(bossBonus, "Score bossBonus")) {}

GameConfig::GameConfig(PlayerStart player, CombatRules combat, int maxCardCost, std::map<NodeType, RewardRule> rewards,
                       ShopRules shop, int restHealPercent, ScoreRules score)
    : player_(std::move(player)),
      combat_(combat),
      maxCardCost_(detail::requireNonNegative(maxCardCost, "maxCardCost")),
      rewards_(std::move(rewards)),
      shop_(std::move(shop)),
      restHealPercent_(detail::requireNonNegative(restHealPercent, "restSite healPercent")),
      score_(score) {
    if (restHealPercent_ > 100) throw std::invalid_argument("restSite healPercent must be <= 100");
    for (const NodeType type : {NodeType::NormalCombat, NodeType::EliteCombat, NodeType::Boss})
        if (rewards_.count(type) == 0) throw std::invalid_argument("rewards: missing a rule for a combat node type");
}

const RewardRule& GameConfig::reward(NodeType type) const {
    const auto it = rewards_.find(type);
    if (it == rewards_.end()) throw std::out_of_range("GameConfig::reward: no reward for this node type");
    return it->second;
}

bool IContentCatalog::hasCard(const std::string& id) const {
    for (const CardDefinition* def : cards())
        if (def->id() == id) return true;
    return false;
}

bool IContentCatalog::hasRelic(const std::string& id) const {
    for (const RelicDefinition* def : relics())
        if (def->id() == id) return true;
    return false;
}

bool IContentCatalog::hasPotion(const std::string& id) const {
    for (const PotionDefinition* def : potions())
        if (def->id() == id) return true;
    return false;
}

}  // namespace game::core
