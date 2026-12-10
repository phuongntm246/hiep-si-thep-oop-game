#pragma once

#include "scenes/UiScene.h"
#include "widgets/CardGrid.h"
#include "widgets/OfferTile.h"
#include "widgets/Toast.h"

#include <game/app/ShopController.h>

#include <vector>

namespace game::ui {

// UC08 shop view: shelf of offers + card removal; failed purchases show the controller's message
// ("Không đủ Vàng", ...) and change nothing. "Rời cửa hàng" completes the stage (auto-save -> Map).
class ShopScene final : public UiScene {
public:
    ShopScene(app::SceneNavigator& nav, const SceneContext& ctx);

    void handleInput(const app::InputSnapshot& input) override;
    void update(float dtSeconds) override;
    void draw() const override;

private:
    void refreshTiles();
    void refreshDeck();
    void showResult(core::ShopResult result);

    app::ShopController controller_;
    std::vector<OfferTile> tiles_;  // offers in order, then the removal service
    CardGrid deck_;
    Button leave_;
    Button cancel_;
    Toast toast_;
    bool removing_ = false;
};

}  // namespace game::ui
