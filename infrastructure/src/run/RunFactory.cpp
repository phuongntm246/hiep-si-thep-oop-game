#include "game/infra/run/RunFactory.h"

#include <stdexcept>
#include <utility>

namespace game::infra {

RunBundle::RunBundle(std::vector<std::unique_ptr<core::StageNode>> stages, std::unique_ptr<core::RunSession> session)
    : stages_(std::move(stages)), session_(std::move(session)) {
    if (!session_) throw std::invalid_argument("RunBundle: null session");
}

RunBundle& RunBundle::operator=(RunBundle&& other) noexcept {
    if (this != &other) {
        session_.reset();  // the old session must not outlive its nodes
        stages_ = std::move(other.stages_);
        session_ = std::move(other.session_);
    }
    return *this;
}

std::vector<std::unique_ptr<core::StageNode>> StageFactory::createMap() const {
    std::vector<std::unique_ptr<core::StageNode>> nodes;
    for (int index = 1; index <= catalog_.stageCount(); ++index) {
        const core::StageDefinition& def = catalog_.stage(index);
        nodes.push_back(std::make_unique<core::StageNode>(def.index(), def.type(), def.title(), def.enemyIds()));
    }
    return nodes;
}

RunBundle RunFactory::assemble(std::unique_ptr<core::Player> player, std::uint32_t seed, int currentStage,
                               core::RunStats stats) const {
    std::vector<std::unique_ptr<core::StageNode>> nodes = stages_.createMap();
    std::vector<core::StageNode*> view;
    view.reserve(nodes.size());
    for (const auto& node : nodes) view.push_back(node.get());
    auto session = std::make_unique<core::RunSession>(std::move(player), std::move(view), seed, currentStage, stats);
    return RunBundle(std::move(nodes), std::move(session));
}

void RunFactory::addRelic(core::Player& player, const std::string& id) const {
    if (player.hasRelic(id)) throw std::invalid_argument("RunFactory: duplicate relic '" + id + "'");
    player.addRelic(relics_.createRelic(id));
}

void RunFactory::addPotion(core::Player& player, const std::string& id) const {
    if (!player.addPotion(potions_.createPotion(id)))
        throw std::invalid_argument("RunFactory: more potions than potion slots");
}

RunBundle RunFactory::newRun(std::uint32_t seed) const {
    const core::PlayerStart& start = catalog_.config().player();
    auto player = std::make_unique<core::Player>(start.name(), start.maxHp(), start.maxHp(), start.maxEnergy(),
                                                 start.gold(), start.potionSlots());
    for (const core::CardCount& entry : start.deck())
        for (int i = 0; i < entry.count(); ++i) player->addCard(cards_.createCard(entry.cardId(), false));
    for (const std::string& id : start.relicIds()) addRelic(*player, id);
    for (const std::string& id : start.potionIds()) addPotion(*player, id);
    return assemble(std::move(player), seed, 1, core::RunStats());
}

RunBundle RunFactory::restore(const core::RunSnapshot& snapshot) const {
    const core::PlayerStart& start = catalog_.config().player();
    auto player = std::make_unique<core::Player>(start.name(), snapshot.maxHp(), snapshot.currentHp(),
                                                 start.maxEnergy(), snapshot.gold(), start.potionSlots());
    for (const core::DeckEntry& entry : snapshot.deck())
        player->addCard(cards_.createCard(entry.cardId(), entry.upgraded()));
    for (const std::string& id : snapshot.relicIds()) addRelic(*player, id);
    const std::vector<std::string>& belt = snapshot.potionIds();
    for (std::size_t slot = 0; slot < belt.size(); ++slot) {
        if (belt[slot].empty()) continue;  // empty slot
        if (!player->addPotionAt(slot, potions_.createPotion(belt[slot])))
            throw std::invalid_argument("RunFactory: more potions than potion slots");
    }
    return assemble(std::move(player), snapshot.seed(), snapshot.currentStage(), snapshot.stats());
}

}  // namespace game::infra
