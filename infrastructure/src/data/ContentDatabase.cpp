#include "game/infra/data/ContentDatabase.h"

#include <stdexcept>
#include <utility>

namespace game::infra {

namespace {

template <class Def>
std::unordered_map<std::string, std::size_t> indexById(const std::vector<Def>& defs, const char* what) {
    std::unordered_map<std::string, std::size_t> index;
    for (std::size_t i = 0; i < defs.size(); ++i)
        if (!index.emplace(defs[i].id(), i).second)
            throw std::invalid_argument(std::string("duplicate ") + what + " id '" + defs[i].id() + "'");
    return index;
}

template <class Def>
const Def& lookup(const std::vector<Def>& defs, const std::unordered_map<std::string, std::size_t>& index,
                  const std::string& id, const char* what) {
    const auto it = index.find(id);
    if (it == index.end()) throw std::out_of_range(std::string("unknown ") + what + " id '" + id + "'");
    return defs[it->second];
}

template <class Def>
std::vector<const Def*> view(const std::vector<Def>& defs) {
    std::vector<const Def*> result;
    result.reserve(defs.size());
    for (const Def& def : defs) result.push_back(&def);
    return result;
}

}  // namespace

ContentDatabase::ContentDatabase(std::vector<core::CardDefinition> cards, std::vector<EnemyDefinition> enemies,
                                 std::vector<core::RelicDefinition> relics, std::vector<core::PotionDefinition> potions,
                                 std::vector<core::StageDefinition> stages, core::GameConfig config)
    : cards_(std::move(cards)),
      enemies_(std::move(enemies)),
      relics_(std::move(relics)),
      potions_(std::move(potions)),
      stages_(std::move(stages)),
      config_(std::move(config)),
      cardIndex_(indexById(cards_, "card")),
      enemyIndex_(indexById(enemies_, "enemy")),
      relicIndex_(indexById(relics_, "relic")),
      potionIndex_(indexById(potions_, "potion")) {
    for (std::size_t i = 0; i < stages_.size(); ++i)
        if (stages_[i].index() != static_cast<int>(i) + 1)
            throw std::invalid_argument("stage indices must be contiguous from 1");
}

const core::CardDefinition& ContentDatabase::card(const std::string& id) const {
    return lookup(cards_, cardIndex_, id, "card");
}
std::vector<const core::CardDefinition*> ContentDatabase::cards() const { return view(cards_); }

const core::RelicDefinition& ContentDatabase::relic(const std::string& id) const {
    return lookup(relics_, relicIndex_, id, "relic");
}
std::vector<const core::RelicDefinition*> ContentDatabase::relics() const { return view(relics_); }

const core::PotionDefinition& ContentDatabase::potion(const std::string& id) const {
    return lookup(potions_, potionIndex_, id, "potion");
}
std::vector<const core::PotionDefinition*> ContentDatabase::potions() const { return view(potions_); }

const core::StageDefinition& ContentDatabase::stage(int index) const {
    if (index < 1 || index > stageCount()) throw std::out_of_range("unknown stage " + std::to_string(index));
    return stages_[static_cast<std::size_t>(index - 1)];
}

const EnemyDefinition& ContentDatabase::enemy(const std::string& id) const {
    return lookup(enemies_, enemyIndex_, id, "enemy");
}
std::vector<const EnemyDefinition*> ContentDatabase::enemies() const { return view(enemies_); }

}  // namespace game::infra
