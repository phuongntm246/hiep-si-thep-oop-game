#pragma once

#include "scenes/UiScene.h"
#include "widgets/Decor.h"
#include "widgets/Toast.h"

#include <game/app/MapController.h>

#include <optional>
#include <vector>

namespace game::core {
class IContentCatalog;
}

namespace game::ui {

// UC02 view: the 10 stage nodes on a winding path (completed / current / locked). Clicking a node asks
// MapController, which opens the node's scene only for the current stage; a rejection shakes the node, shows a
// toast and changes nothing.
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
    Vector2 pathPoint(float position) const;  // position = node index, fractional between nodes
    Vector2 nodeCenter(std::size_t index) const;
    std::optional<std::size_t> nodeAt(app::Vec2 point) const;
    float reached() const;  // path position the run has reached (index of the open node)
    void drawBoard() const;
    void drawPath() const;
    void drawNode(std::size_t index) const;
    void drawDestination() const;

    app::MapController controller_;
    const core::IContentCatalog& catalog_;             // status-bar tooltips
    std::vector<app::MapController::NodeView> nodes_;  // refreshed on enter/resume
    Button deck_;
    Button pause_;
    Toast toast_;
    std::optional<std::size_t> hovered_;
    std::optional<std::size_t> rejected_;  // node shaking after a refused click
    float rejectTime_ = 0.0f;
    app::Vec2 mouse_{};
    decor::AnimClock clock_;
};

}  // namespace game::ui
