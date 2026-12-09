#include "game/core/run/TreasureEvent.h"

#include <stdexcept>
#include <utility>

#include "../Require.h"
#include "ContentPicker.h"
#include "game/core/run/TreasureGenerator.h"

namespace game::core {

GoldOption::GoldOption(int amount) : amount_(detail::requireNonNegative(amount, "GoldOption amount")) {}

std::string GoldOption::label() const { return "Nhận " + std::to_string(amount_) + " Vàng"; }

void GoldOption::apply(RunSession& session) const { session.player().addGold(amount_); }

RelicOption::RelicOption(const RelicDefinition& relic, const IRelicFactory& factory) : relic_(relic), factory_(factory) {}

std::string RelicOption::label() const { return "Nhận Di vật: " + relic_.name(); }

void RelicOption::apply(RunSession& session) const { session.player().addRelic(factory_.createRelic(relic_.id())); }

TreasureEvent::TreasureEvent(std::vector<std::unique_ptr<IEventOption>> options) : options_(std::move(options)) {
    detail::requireNonEmpty(options_, "TreasureEvent options");
}

bool TreasureEvent::choose(RunSession& session, std::size_t index) {
    if (chosen_ || index >= options_.size()) return false;
    options_[index]->apply(session);
    chosen_ = index;
    return true;
}

TreasureGenerator::TreasureGenerator(const IContentCatalog& catalog, const IRelicFactory& relics)
    : catalog_(catalog), relics_(relics) {}

TreasureEvent TreasureGenerator::generate(const RunSession& session, IRandom& rng) const {
    if (session.isFinished() || session.currentNode().nodeType() != NodeType::EventTreasure)
        throw std::logic_error("TreasureGenerator::generate: current node is not an EventTreasure");

    std::vector<std::unique_ptr<IEventOption>> options;
    for (const EventOptionSpec& spec : catalog_.stage(session.currentStage()).eventOptions()) {
        switch (spec.kind()) {
            case EventOptionKind::Gold: options.push_back(std::make_unique<GoldOption>(spec.amount())); break;
            case EventOptionKind::RandomRelic: {
                std::vector<const RelicDefinition*> pool;
                for (const RelicDefinition* relic : detail::unownedRelics(catalog_, session.player()))
                    if (relic->tier() == spec.relicTier()) pool.push_back(relic);
                if (!pool.empty())
                    options.push_back(std::make_unique<RelicOption>(*detail::takeRandom(pool, rng), relics_));
                break;
            }
        }
    }
    return TreasureEvent(std::move(options));
}

}  // namespace game::core
