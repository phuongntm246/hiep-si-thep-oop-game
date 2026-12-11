#pragma once

#include <cstddef>
#include <string>

#include "game/app/ActiveRun.h"
#include "game/app/AppServices.h"
#include "game/app/SceneNavigator.h"
#include "game/app/StageFlow.h"
#include "game/core/run/Shop.h"

namespace game::app {

// UC08 shop: wraps core::Shop. Failed purchases change nothing; the reason is shown (NotEnoughGold -> "Không đủ Vàng").
class ShopController final {
public:
    ShopController(AppServices& services, ActiveRun& run, SceneNavigator& nav);

    std::size_t offerCount() const noexcept { return shop_.offerCount(); }
    const core::ShopOffer& offer(std::size_t index) const { return shop_.offer(index); }  // name/description included
    int removalPrice() const noexcept { return shop_.removalPrice(); }
    bool removalAvailable() const noexcept { return shop_.removalAvailable(); }
    int gold() const { return run_.session().gold(); }
    const core::RunSession& session() const { return run_.session(); }
    // Price check only (sold-out and other preconditions are reported by buy/removeCard); the view colours prices.
    bool canAfford(std::size_t offerIndex) const { return gold() >= shop_.offer(offerIndex).price(); }
    bool canAffordRemoval() const { return gold() >= shop_.removalPrice(); }

    core::ShopResult buy(std::size_t offerIndex);
    core::ShopResult removeCard(std::size_t masterDeckIndex);
    const std::string& message() const noexcept { return message_; }
    void leave();  // StageFlow::completeStage
    void openPause();

private:
    void report(core::ShopResult result);

    ActiveRun& run_;
    SceneNavigator& nav_;
    StageFlow flow_;
    core::Shop shop_;
    std::string message_;
};

}  // namespace game::app
