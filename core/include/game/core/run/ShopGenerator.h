#pragma once

#include "game/core/IRandom.h"
#include "game/core/run/IContentCatalog.h"
#include "game/core/run/IItemFactories.h"
#include "game/core/run/RunSession.h"
#include "game/core/run/Shop.h"

namespace game::core {

// Builds the stock of the current Shop node from its layout and the shop rules (UC08):
// distinct non-basic cards (rarity weighted), distinct potions, distinct relics the player does not own
// of a tier the shop prices (starter relics are treasure-only). Factories are borrowed and outlive shops.
class ShopGenerator final {
public:
    ShopGenerator(const IContentCatalog& catalog, const ICardFactory& cards, const IRelicFactory& relics,
                  const IPotionFactory& potions);

    Shop generate(const RunSession& session, IRandom& rng) const;  // std::logic_error unless at a Shop node

private:
    const IContentCatalog& catalog_;
    const ICardFactory& cards_;
    const IRelicFactory& relics_;
    const IPotionFactory& potions_;
};

}  // namespace game::core
