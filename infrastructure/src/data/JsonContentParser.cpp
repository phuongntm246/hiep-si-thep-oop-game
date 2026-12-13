#include "data/JsonContentParser.h"

#include <map>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "game/core/Random.h"
#include "game/infra/factories/EnemyFactory.h"
#include "json/JsonValue.h"

namespace game::infra {

using core::EffectSpec;
using json::JsonDocument;
using json::JsonValue;

namespace {

// Runs a definition constructor; its precondition failures become errors at `where`.
template <class Build>
auto build(const JsonValue& where, Build&& make) -> decltype(make()) {
    try {
        return make();
    } catch (const std::logic_error& e) {  // invalid_argument / out_of_range from validating constructors
        where.fail(std::string("giá trị không hợp lệ: ") + e.what());
    }
}

template <class E>
E parseKey(const JsonValue& where, const std::string& key, std::initializer_list<std::pair<const char*, E>> names) {
    for (const auto& entry : names)
        if (key == entry.first) return entry.second;
    where.fail("khóa không hợp lệ \"" + key + "\"");
}

std::vector<std::string> stringList(const JsonValue& array) {
    std::vector<std::string> result;
    for (const JsonValue& item : array.items()) result.push_back(item.text());
    return result;
}

std::vector<std::string> optionalStringList(const JsonValue& object, const std::string& key) {
    const std::optional<JsonValue> member = object.find(key);
    return member ? stringList(*member) : std::vector<std::string>{};
}

void requireUnique(std::set<std::string>& seen, const JsonValue& idNode, const std::string& id) {
    if (!seen.insert(id).second) idNode.fail("trùng id \"" + id + "\"");
}

const std::initializer_list<std::pair<const char*, core::Rarity>> kRarities{
    {"basic", core::Rarity::Basic}, {"common", core::Rarity::Common},
    {"uncommon", core::Rarity::Uncommon}, {"rare", core::Rarity::Rare}};
const std::initializer_list<std::pair<const char*, core::Targeting>> kTargetings{
    {"self", core::Targeting::Self}, {"singleEnemy", core::Targeting::SingleEnemy},
    {"allEnemies", core::Targeting::AllEnemies}};
const std::initializer_list<std::pair<const char*, core::RelicTier>> kRelicTiers{
    {"starter", core::RelicTier::Starter}, {"common", core::RelicTier::Common},
    {"uncommon", core::RelicTier::Uncommon}};
const std::initializer_list<std::pair<const char*, core::NodeType>> kNodeTypes{
    {"NormalCombat", core::NodeType::NormalCombat}, {"EventTreasure", core::NodeType::EventTreasure},
    {"RestSite", core::NodeType::RestSite},         {"Shop", core::NodeType::Shop},
    {"EliteCombat", core::NodeType::EliteCombat},   {"Boss", core::NodeType::Boss}};

// The per-file parsing steps; holds the registries used to validate effect and AI types.
class ContentReader final {
public:
    ContentReader(const EffectRegistry& effects, const AiRegistry& ais) : effects_(effects), ais_(ais) {}

    EffectSpec effect(const JsonValue& node) const {
        const JsonValue typeNode = node.at("type");
        const std::string type = typeNode.text();
        if (!effects_.has(type)) typeNode.fail("loại hiệu ứng không hợp lệ \"" + type + "\"");
        const std::optional<JsonValue> targetNode = node.find("target");
        const core::EffectTarget target =
            targetNode ? targetNode->enumeration<core::EffectTarget>({{"enemy", core::EffectTarget::Enemy},
                                                                      {"self", core::EffectTarget::Self},
                                                                      {"allEnemies", core::EffectTarget::AllEnemies}})
                       : core::EffectTarget::Enemy;
        EffectSpec spec = build(node, [&] { return EffectSpec(type, node.at("value").integer(), node.integerOr("times", 1), target); });
        build(node, [&] { return effects_.create(spec); });  // creator-level rules (e.g. times on a non-attack)
        return spec;
    }

    // hasChosenTarget = false for Self/AllEnemies cards and potions and for relics: an effect aimed at
    // "the chosen enemy" would silently do nothing there, so it is rejected.
    std::vector<EffectSpec> effectList(const JsonValue& array, bool hasChosenTarget) const {
        std::vector<EffectSpec> specs;
        for (const JsonValue& item : array.items()) {
            EffectSpec spec = effect(item);
            if (!hasChosenTarget && spec.target() == core::EffectTarget::Enemy && effects_.usesTarget(spec.type()))
                item.fail("hiệu ứng nhắm kẻ địch được chọn nhưng thẻ không chọn mục tiêu (hãy đặt \"target\")");
            specs.push_back(std::move(spec));
        }
        if (specs.empty()) array.fail("cần ít nhất một hiệu ứng");
        return specs;
    }

    core::GameConfig config(const JsonValue& root) const {
        const JsonValue player = root.at("player");
        std::vector<core::CardCount> deck;
        for (const JsonValue& entry : player.at("startingDeck").items())
            deck.push_back(build(entry, [&] { return core::CardCount(entry.at("id").text(), entry.at("count").integer()); }));
        core::PlayerStart start = build(player, [&] {
            return core::PlayerStart(player.at("name").text(), player.at("maxHp").integer(),
                                     player.at("maxEnergy").integer(), player.at("startingGold").integer(),
                                     player.at("potionSlots").integer(), std::move(deck),
                                     optionalStringList(player, "startingRelics"),
                                     optionalStringList(player, "startingPotions"));
        });

        const JsonValue combat = root.at("combat");
        core::CombatRules rules = build(combat, [&] {
            return core::CombatRules(combat.at("drawPerTurn").integer(), combat.at("maxHandSize").integer(),
                                     combat.at("weakDamageMultiplier").number(),
                                     combat.at("vulnerableDamageMultiplier").number());
        });

        std::map<core::NodeType, core::RewardRule> rewards;
        for (const auto& [key, rule] : root.at("rewards").members()) {
            const core::NodeType type = parseKey(rule, key, kNodeTypes);
            if (!core::isCombat(type)) rule.fail("chỉ chặng chiến đấu mới có phần thưởng");
            rewards.emplace(type, rewardRule(rule));
        }

        const JsonValue shop = root.at("shop");
        core::ShopRules shopRules = build(shop, [&] {
            return core::ShopRules(priceTable(shop.at("cardPrices"), kRarities),
                                   priceTable(shop.at("potionPrices"), kRarities),
                                   priceTable(shop.at("relicPrices"), kRelicTiers), weights(shop.at("cardRarityWeights")),
                                   shop.at("removalPrice").integer(), shop.at("minDeckSize").integer());
        });

        const JsonValue score = root.at("score");
        core::ScoreRules scoreRules = build(score, [&] {
            return core::ScoreRules(score.at("perFloor").integer(), score.at("perEnemy").integer(),
                                    score.at("perElite").integer(), score.at("bossBonus").integer());
        });

        return build(root, [&] {
            return core::GameConfig(std::move(start), rules, root.at("cards").at("maxCost").integer(), std::move(rewards),
                                    std::move(shopRules), root.at("restSite").at("healPercent").integer(), scoreRules);
        });
    }

    std::vector<core::CardDefinition> cards(const JsonValue& root, int maxCost) const {
        std::vector<core::CardDefinition> result;
        std::set<std::string> seen;
        for (const JsonValue& node : root.at("cards").items()) {
            const JsonValue idNode = node.at("id");
            const std::string id = idNode.text();
            requireUnique(seen, idNode, id);
            const auto targeting = node.at("targeting").enumeration(kTargetings);
            const bool chosen = targeting == core::Targeting::SingleEnemy;
            core::CardVersionDefinition base = cardVersion(node.at("base"), chosen, maxCost);
            core::CardVersionDefinition upgraded = cardVersion(node.at("upgraded"), chosen, maxCost);
            result.push_back(build(node, [&] {
                return core::CardDefinition(
                    id, node.at("title").text(),
                    node.at("type").enumeration<core::CardType>({{"Attack", core::CardType::Attack},
                                                                 {"Skill", core::CardType::Skill},
                                                                 {"Power", core::CardType::Power}}),
                    node.at("rarity").enumeration(kRarities), targeting, std::move(base), std::move(upgraded));
            }));
        }
        return result;
    }

    std::vector<core::RelicDefinition> relics(const JsonValue& root) const {
        std::vector<core::RelicDefinition> result;
        std::set<std::string> seen;
        for (const JsonValue& node : root.at("relics").items()) {
            const JsonValue idNode = node.at("id");
            const std::string id = idNode.text();
            requireUnique(seen, idNode, id);
            result.push_back(build(node, [&] {
                return core::RelicDefinition(
                    id, node.at("name").text(), node.at("desc").text(), node.at("tier").enumeration(kRelicTiers),
                    node.at("trigger").enumeration<core::RelicTrigger>(
                        {{"onBattleStart", core::RelicTrigger::OnBattleStart},
                         {"onTurnStart", core::RelicTrigger::OnTurnStart},
                         {"onBattleWon", core::RelicTrigger::OnBattleWon}}),
                    effectList(node.at("effects"), false));
            }));
        }
        return result;
    }

    std::vector<core::PotionDefinition> potions(const JsonValue& root) const {
        std::vector<core::PotionDefinition> result;
        std::set<std::string> seen;
        for (const JsonValue& node : root.at("potions").items()) {
            const JsonValue idNode = node.at("id");
            const std::string id = idNode.text();
            requireUnique(seen, idNode, id);
            const auto targeting = node.at("targeting").enumeration(kTargetings);
            result.push_back(build(node, [&] {
                return core::PotionDefinition(id, node.at("name").text(), node.at("desc").text(),
                                              node.at("rarity").enumeration(kRarities), targeting,
                                              effectList(node.at("effects"), targeting == core::Targeting::SingleEnemy));
            }));
        }
        return result;
    }

    std::vector<EnemyDefinition> enemies(const JsonValue& root) const {
        std::vector<EnemyDefinition> result;
        std::set<std::string> seen;
        for (const JsonValue& node : root.at("enemies").items()) {
            const JsonValue idNode = node.at("id");
            const std::string id = idNode.text();
            requireUnique(seen, idNode, id);
            std::vector<MoveDefinition> moves;
            for (const auto& [moveId, move] : node.at("moves").members()) {
                moves.push_back(build(move, [&] {
                    return MoveDefinition(moveId, move.at("name").text(), intent(move.at("intent")),
                                          effectList(move.at("effects"), true));
                }));
            }
            const JsonValue aiNode = node.at("ai");
            AiSpec spec = ai(aiNode);
            result.push_back(build(aiNode, [&] {
                return EnemyDefinition(id, node.at("name").text(),
                                       node.at("tier").enumeration<EnemyTier>({{"normal", EnemyTier::Normal},
                                                                               {"elite", EnemyTier::Elite},
                                                                               {"boss", EnemyTier::Boss}}),
                                       node.at("maxHp").integer(), std::move(moves), std::move(spec));
            }));
        }
        return result;
    }

    std::vector<core::StageDefinition> stages(const JsonValue& root) const {
        std::vector<core::StageDefinition> result;
        for (const JsonValue& node : root.at("stages").items()) {
            const JsonValue indexNode = node.at("index");
            const int expected = static_cast<int>(result.size()) + 1;
            if (indexNode.integer() != expected)
                indexNode.fail("số thứ tự chặng phải liên tục từ 1 (cần " + std::to_string(expected) + ")");

            std::optional<core::ShopLayout> shop;
            if (const std::optional<JsonValue> shopNode = node.find("shop")) {
                shop = build(*shopNode, [&] {
                    return core::ShopLayout(shopNode->at("cards").integer(), shopNode->at("potions").integer(),
                                            shopNode->at("relics").integer(), shopNode->at("cardRemoval").boolean());
                });
            }
            std::vector<core::EventOptionSpec> options;
            if (const std::optional<JsonValue> eventNode = node.find("event")) {
                for (const JsonValue& option : eventNode->at("options").items()) options.push_back(eventOption(option));
            }
            result.push_back(build(node, [&] {
                return core::StageDefinition(expected, node.at("type").enumeration(kNodeTypes), node.at("title").text(),
                                             optionalStringList(node, "enemies"), std::move(shop), std::move(options));
            }));
        }
        if (result.empty()) root.at("stages").fail("cần ít nhất một chặng");
        return result;
    }

private:
    core::CardVersionDefinition cardVersion(const JsonValue& node, bool hasChosenTarget, int maxCost) const {
        const JsonValue costNode = node.at("cost");
        const int cost = costNode.integer();
        if (cost < 0 || cost > maxCost) costNode.fail("chi phí phải trong khoảng 0.." + std::to_string(maxCost));
        return build(node, [&] {
            return core::CardVersionDefinition(cost, node.booleanOr("exhaust", false), node.at("desc").text(),
                                               effectList(node.at("effects"), hasChosenTarget));
        });
    }

    static core::IntentType intent(const JsonValue& node) {
        return node.enumeration<core::IntentType>({{"attack", core::IntentType::Attack},
                                                   {"defend", core::IntentType::Defend},
                                                   {"buff", core::IntentType::Buff},
                                                   {"debuff", core::IntentType::Debuff},
                                                   {"attackBuff", core::IntentType::AttackBuff},
                                                   {"attackDebuff", core::IntentType::AttackDebuff},
                                                   {"attackDefend", core::IntentType::AttackDefend}});
    }

    // Generic: reads every known AI field that is present; the AI's creator checks which ones it needs.
    AiSpec ai(const JsonValue& node) const {
        const JsonValue typeNode = node.at("type");
        const std::string type = typeNode.text();
        if (!ais_.has(type)) typeNode.fail("loại AI không hợp lệ \"" + type + "\"");
        std::vector<WeightedMove> weighted;
        if (const std::optional<JsonValue> moves = node.find("moves")) {
            for (const JsonValue& entry : moves->items())
                weighted.push_back(build(entry, [&] { return WeightedMove(entry.at("move").text(), entry.at("weight").integer()); }));
        }
        std::optional<int> maxConsecutive;
        if (const std::optional<JsonValue> value = node.find("maxConsecutive")) maxConsecutive = value->integer();
        std::optional<int> thresholdHp;
        if (const std::optional<JsonValue> value = node.find("thresholdHp")) thresholdHp = value->integer();
        std::vector<EffectSpec> onEnter;
        if (const std::optional<JsonValue> value = node.find("onEnter")) onEnter = effectList(*value, true);
        std::vector<AiSpec> phases;
        for (const char* key : {"phase1", "phase2"})
            if (const std::optional<JsonValue> phase = node.find(key)) phases.push_back(ai(*phase));
        return build(node, [&] {
            return AiSpec(type, optionalStringList(node, "opening"), optionalStringList(node, "loop"), std::move(weighted),
                          maxConsecutive, thresholdHp, std::move(onEnter), std::move(phases));
        });
    }

    static core::EventOptionSpec eventOption(const JsonValue& node) {
        const JsonValue typeNode = node.at("type");
        const std::string type = typeNode.text();
        if (type == "gold") {
            return build(node, [&] { return core::EventOptionSpec::gold(node.at("value").integer(), node.at("label").text()); });
        }
        if (type == "randomRelic") {
            return build(node, [&] {
                return core::EventOptionSpec::randomRelic(node.at("tier").enumeration(kRelicTiers), node.at("label").text());
            });
        }
        typeNode.fail("loại lựa chọn sự kiện không hợp lệ \"" + type + "\"");
    }

    static core::RarityWeights weights(const JsonValue& node) {
        return build(node, [&] {
            return core::RarityWeights(node.at("common").integer(), node.at("uncommon").integer(), node.at("rare").integer());
        });
    }

    static core::RewardRule rewardRule(const JsonValue& node) {
        const JsonValue gold = node.at("gold");
        const JsonValue cards = node.at("cards");
        std::set<core::RelicTier> tiers = relicTiers(node.at("relicTiers"));
        return build(node, [&] {
            return core::RewardRule(build(gold, [&] { return core::GoldRange(gold.at("min").integer(), gold.at("max").integer()); }),
                                    cards.at("count").integer(), weights(cards.at("weights")),
                                    cards.at("guaranteedRare").integer(), std::move(tiers));
        });
    }

    static std::set<core::RelicTier> relicTiers(const JsonValue& array) {
        std::set<core::RelicTier> tiers;
        for (const JsonValue& item : array.items())
            if (!tiers.insert(item.enumeration(kRelicTiers)).second) item.fail("trùng cấp di vật");
        return tiers;
    }

    template <class E>
    static std::map<E, int> priceTable(const JsonValue& node, std::initializer_list<std::pair<const char*, E>> names) {
        std::map<E, int> prices;
        for (const auto& [key, value] : node.members()) prices.emplace(parseKey(value, key, names), value.integer());
        return prices;
    }

    const EffectRegistry& effects_;
    const AiRegistry& ais_;
};

void requireKnown(const JsonValue& where, bool known, const std::string& what, const std::string& id) {
    if (!known) where.fail("không có " + what + " với id \"" + id + "\"");
}

}  // namespace

std::unique_ptr<ContentDatabase> JsonContentParser::load() const {
    const ContentReader reader(effects_, ais_);
    const JsonDocument configDoc = JsonDocument::load(dataDir_ / "config.json");
    const JsonDocument cardsDoc = JsonDocument::load(dataDir_ / "cards.json");
    const JsonDocument relicsDoc = JsonDocument::load(dataDir_ / "relics.json");
    const JsonDocument potionsDoc = JsonDocument::load(dataDir_ / "potions.json");
    const JsonDocument enemiesDoc = JsonDocument::load(dataDir_ / "enemies.json");
    const JsonDocument stagesDoc = JsonDocument::load(dataDir_ / "stages.json");

    core::GameConfig config = reader.config(configDoc.root());
    std::vector<core::CardDefinition> cards = reader.cards(cardsDoc.root(), config.maxCardCost());
    std::vector<core::RelicDefinition> relics = reader.relics(relicsDoc.root());
    std::vector<core::PotionDefinition> potions = reader.potions(potionsDoc.root());
    std::vector<EnemyDefinition> enemies = reader.enemies(enemiesDoc.root());
    std::vector<core::StageDefinition> stages = reader.stages(stagesDoc.root());

    // Cross-file references.
    auto database = std::make_unique<ContentDatabase>(std::move(cards), std::move(enemies), std::move(relics),
                                                      std::move(potions), std::move(stages), std::move(config));
    const JsonValue player = configDoc.root().at("player");
    const std::vector<JsonValue> deckNodes = player.at("startingDeck").items();
    for (const JsonValue& entry : deckNodes)
        requireKnown(entry.at("id"), database->hasCard(entry.at("id").text()), "thẻ bài", entry.at("id").text());
    if (const std::optional<JsonValue> relicNodes = player.find("startingRelics")) {
        std::set<std::string> startingRelics;  // a relic is held once: a duplicate would only fail at "Chơi mới"
        for (const JsonValue& id : relicNodes->items()) {
            requireKnown(id, database->hasRelic(id.text()), "di vật", id.text());
            requireUnique(startingRelics, id, id.text());
        }
    }
    if (const std::optional<JsonValue> potionNodes = player.find("startingPotions"))
        for (const JsonValue& id : potionNodes->items()) requireKnown(id, database->hasPotion(id.text()), "bình thuốc", id.text());

    std::set<std::string> enemyIds;
    for (const EnemyDefinition* enemy : database->enemies()) enemyIds.insert(enemy->id());
    for (const JsonValue& stage : stagesDoc.root().at("stages").items())
        if (const std::optional<JsonValue> list = stage.find("enemies"))
            for (const JsonValue& id : list->items()) requireKnown(id, enemyIds.count(id.text()) != 0, "kẻ địch", id.text());

    // Build every enemy once so AI-level rules (fields a creator needs, phase threshold) fail at startup.
    const EnemyFactory factory(*database, effects_, ais_);
    core::Random probe(0);
    const std::vector<JsonValue> enemyNodes = enemiesDoc.root().at("enemies").items();
    const std::vector<const EnemyDefinition*> defs = database->enemies();
    for (std::size_t i = 0; i < defs.size(); ++i)
        build(enemyNodes[i].at("ai"), [&] { return factory.create(defs[i]->id(), probe); });
    return database;
}

std::unique_ptr<ContentDatabase> ContentDatabase::loadFrom(const std::filesystem::path& dataDir) {
    const EffectRegistry effects = EffectRegistry::withDefaults();
    const AiRegistry ais = AiRegistry::withDefaults();
    return loadFrom(dataDir, effects, ais);
}

std::unique_ptr<ContentDatabase> ContentDatabase::loadFrom(const std::filesystem::path& dataDir,
                                                           const EffectRegistry& effects, const AiRegistry& ais) {
    return JsonContentParser(dataDir, effects, ais).load();
}

}  // namespace game::infra
