#pragma once

#include "game/core/IRandom.h"
#include "game/core/run/IContentCatalog.h"
#include "game/core/run/IItemFactories.h"
#include "game/core/run/RunSession.h"
#include "game/core/run/TreasureEvent.h"

namespace game::core {

// Resolves the current EventTreasure node's option specs into a TreasureEvent: a "random relic" option
// becomes one concrete relic of that tier the player does not own (omitted if none is left).
class TreasureGenerator final {
public:
    TreasureGenerator(const IContentCatalog& catalog, const IRelicFactory& relics);
    TreasureEvent generate(const RunSession& session, IRandom& rng) const;  // std::logic_error unless at EventTreasure

private:
    const IContentCatalog& catalog_;
    const IRelicFactory& relics_;
};

}  // namespace game::core
