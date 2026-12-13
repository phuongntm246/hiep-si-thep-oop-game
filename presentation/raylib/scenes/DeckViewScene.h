#pragma once

#include "scenes/UiScene.h"
#include "widgets/CardGrid.h"
#include "widgets/Decor.h"
#include "widgets/SegmentedControl.h"

namespace game::ui {

// Overlay listing the master deck (read-only view of the run's player) with card-type filter tabs.
// ESC / "Quay lại" pops it.
class DeckViewScene final : public UiScene {
public:
    DeckViewScene(app::SceneNavigator& nav, const SceneContext& ctx);

    void onEnter() override;
    void handleInput(const app::InputSnapshot& input) override;
    void update(float dtSeconds) override;
    void draw() const override;
    bool isOverlay() const override { return true; }

private:
    void applyFilter();  // display filter only: the deck itself is never touched

    const app::ActiveRun& run_;  // read-only
    SegmentedControl filter_;    // "Tất cả" + one tab per card type
    CardGrid grid_;
    Button back_;
    decor::AnimClock clock_;
};

}  // namespace game::ui
