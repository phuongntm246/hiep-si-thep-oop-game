#include "game/core/run/TreasureEvent.h"

#include <stdexcept>
#include <utility>

#include "../Require.h"
#include "ContentPicker.h"
#include "game/core/run/TreasureGenerator.h"

namespace game::core {

namespace {

// Replaces every occurrence of placeholder in text by value.
std::string fill(std::string text, const std::string& placeholder, const std::string& value) {
    for (std::size_t at = text.find(placeholder); at != std::string::npos; at = text.find(placeholder, at + value.size()))
        text.replace(at, placeholder.size(), value);
    return text;
}

}  // namespace

GoldOption::GoldOption(int amount, std::string labelTemplate)
    : amount_(detail::requireNonNegative(amount, "GoldOption amount")), labelTemplate_(std::move(labelTemplate)) {}

std::string GoldOption::label() const { return fill(labelTemplate_, "{value}", std::to_string(amount_)); }

void GoldOption::apply(RunSession& session) const { session.player().addGold(amount_); }

RelicOption::RelicOption(const RelicDefinition& relic, const IRelicFactory& factory, std::string labelTemplate)
    : relic_(relic), factory_(factory), labelTemplate_(std::move(labelTemplate)) {}

std::string RelicOption::label() const { return fill(labelTemplate_, "{name}", relic_.name()); }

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
            case EventOptionKind::Gold: options.push_back(std::make_unique<GoldOption>(spec.amount(), spec.label())); break;
            case EventOptionKind::RandomRelic: {
                std::vector<const RelicDefinition*> pool;
                for (const RelicDefinition* relic : detail::unownedRelics(catalog_, session.player()))
                    if (relic->tier() == spec.relicTier()) pool.push_back(relic);
                if (!pool.empty())
                    options.push_back(std::make_unique<RelicOption>(*detail::takeRandom(pool, rng), relics_, spec.label()));
                break;
            }
        }
    }
    return TreasureEvent(std::move(options));
}

}  // namespace game::core
