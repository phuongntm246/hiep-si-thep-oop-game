#pragma once

#include "scenes/UiScene.h"
#include "widgets/CardGrid.h"

namespace game::ui {

// Overlay listing the master deck (read-only view of the run's player). ESC / "Quay lại" pops it.
class DeckViewScene final : public UiScene {
public:
    DeckViewScene(app::SceneNavigator& nav, const SceneContext& ctx);

    void onEnter() override;
    void handleInput(const app::InputSnapshot& input) override;
    void update(float dtSeconds) override;
    void draw() const override;
    bool isOverlay() const override { return true; }

private:
    const app::ActiveRun& run_;  // read-only
    CardGrid grid_;
    Button back_;
};

}  // namespace game::ui
