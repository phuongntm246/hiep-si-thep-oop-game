#pragma once

#include "scenes/UiScene.h"
#include "widgets/Toast.h"

#include <game/app/MapController.h>

#include <vector>

namespace game::ui {

// UC02 view: the 10 stage nodes (completed / current / locked). Clicking a node asks MapController, which
// opens the node's scene only for the current stage; a rejection is shown as a toast and nothing changes.
class MapScene final : public UiScene {
public:
    MapScene(app::SceneNavigator& nav, const SceneContext& ctx);

    void onEnter() override;
    void onResume() override;
    void handleInput(const app::InputSnapshot& input) override;
    void update(float dtSeconds) override;
    void draw() const override;

private:
    void refresh();  // node states + a pending auto-save failure toast
    static Vector2 nodeCenter(std::size_t index, std::size_t count);
    std::optional<std::size_t> nodeAt(app::Vec2 point) const;

    app::MapController controller_;
    std::vector<app::MapController::NodeView> nodes_;  // refreshed on enter/resume
    Button deck_;
    Button pause_;
    Toast toast_;
    std::optional<std::size_t> hovered_;
    float time_ = 0.0f;
};

}  // namespace game::ui
