#pragma once

#include "scenes/UiScene.h"
#include "widgets/CardGrid.h"
#include "widgets/Decor.h"
#include "widgets/OfferTile.h"
#include "widgets/Toast.h"

#include <game/app/ShopController.h>

#include <memory>
#include <vector>

namespace game::core {
class Card;
class IContentCatalog;
}  // namespace game::core

namespace game::ui {

// UC08 shop view: shelves of offers + card removal; failed purchases shake the item, show the controller's
// message ("Không đủ Vàng", ...) and change nothing. "Rời cửa hàng" completes the stage (auto-save -> Map).
class ShopScene final : public UiScene {
public:
    ShopScene(app::SceneNavigator& nav, const SceneContext& ctx);
    ~ShopScene() override;

    void handleInput(const app::InputSnapshot& input) override;
    void update(float dtSeconds) override;
    void draw() const override;

private:
    void layoutTiles();   // once: card offers on the top shelf, other goods + removal on the lower one
    void refreshTiles();  // prices / sold flags from the controller
    void refreshDeck();
    void showResult(core::ShopResult result, std::size_t tileIndex);
    OfferTile::Content contentOf(std::size_t offerIndex) const;
    OfferTile::Content removalContent() const;

    app::ShopController controller_;
    const core::IContentCatalog& catalog_;              // status-bar tooltips
    std::vector<std::unique_ptr<core::Card>> previews_;  // face of each card offer (null for other goods)
    std::vector<OfferTile> tiles_;                       // offers in order, then the removal service
    CardGrid deck_;
    Button leave_;
    Button cancel_;
    Toast toast_;
    bool removing_ = false;
    app::Vec2 mouse_{};
    decor::AnimClock clock_;
};

}  // namespace game::ui
