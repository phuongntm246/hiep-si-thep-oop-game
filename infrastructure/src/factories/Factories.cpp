#include <utility>

#include "game/infra/factories/EnemyFactory.h"
#include "game/infra/factories/ItemFactories.h"

namespace game::infra {

namespace {

core::CardVersion buildVersion(const core::CardVersionDefinition& def, const EffectRegistry& effects) {
    return core::CardVersion(def.cost(), def.exhaust(), def.description(), effects.createAll(def.effects()));
}

}  // namespace

std::unique_ptr<core::Card> CardFactory::createCard(const std::string& id, bool upgraded) const {
    const core::CardDefinition& def = catalog_.card(id);
    auto card = std::make_unique<core::Card>(def.id(), def.title(), def.type(), def.rarity(), def.targeting(),
                                             buildVersion(def.base(), effects_), buildVersion(def.upgraded(), effects_));
    if (upgraded) card->upgrade();
    return card;
}

std::unique_ptr<core::Relic> RelicFactory::createRelic(const std::string& id) const {
    const core::RelicDefinition& def = catalog_.relic(id);
    return std::make_unique<core::Relic>(def.id(), def.name(), def.trigger(), effects_.createAll(def.effects()));
}

std::unique_ptr<core::Potion> PotionFactory::createPotion(const std::string& id) const {
    const core::PotionDefinition& def = catalog_.potion(id);
    return std::make_unique<core::Potion>(def.id(), def.name(), def.targeting(), effects_.createAll(def.effects()));
}

std::unique_ptr<core::Enemy> EnemyFactory::create(const std::string& enemyId, core::IRandom& battleRng) const {
    const EnemyDefinition& def = content_.enemy(enemyId);
    const AiBuildContext ctx(def, effects_, ais_, battleRng);
    return std::make_unique<core::Enemy>(def.id(), def.name(), def.maxHp(), ais_.create(def.ai(), ctx));
}

std::vector<std::unique_ptr<core::Enemy>> EnemyFactory::createEncounter(const core::StageNode& node,
                                                                        core::IRandom& battleRng) const {
    if (!node.isCombat()) throw std::invalid_argument("EnemyFactory::createEncounter: not a combat node");
    std::vector<std::unique_ptr<core::Enemy>> enemies;
    enemies.reserve(node.enemyIds().size());
    for (const std::string& id : node.enemyIds()) enemies.push_back(create(id, battleRng));
    return enemies;
}

}  // namespace game::infra
