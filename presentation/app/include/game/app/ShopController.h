#pragma once

#include <cstddef>
#include <string>
#include <vector>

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

    const std::vector<core::ShopOffer>& offers() const noexcept { return shop_.offers(); }
    std::string offerName(std::size_t index) const;         // card title / potion / relic name
    std::string offerDescription(std::size_t index) const;
    int removalPrice() const noexcept { return shop_.removalPrice(); }
    bool removalAvailable() const noexcept { return shop_.removalAvailable(); }
    int gold() const { return run_.session().gold(); }
    const core::RunSession& session() const { return run_.session(); }

    core::ShopResult buy(std::size_t offerIndex);
    core::ShopResult removeCard(std::size_t masterDeckIndex);
    const std::string& message() const noexcept { return message_; }
    void leave();  // StageFlow::completeStage
    void openPause();

private:
    void report(core::ShopResult result);

    AppServices& services_;
    ActiveRun& run_;
    SceneNavigator& nav_;
    StageFlow flow_;
    core::Shop shop_;
    std::string message_;
};

}  // namespace game::app
