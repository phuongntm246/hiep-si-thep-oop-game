#pragma once

#include "scenes/UiScene.h"

#include <game/app/EventController.h>

#include <vector>

namespace game::ui {

// UC08 treasure event view: one button per option (relic / gold), then "Tiếp tục".
class EventScene final : public UiScene {
public:
    EventScene(app::SceneNavigator& nav, const SceneContext& ctx);

    void handleInput(const app::InputSnapshot& input) override;
    void update(float dtSeconds) override;
    void draw() const override;

private:
    const app::ActiveRun& run_;  // read-only: status bar
    app::EventController controller_;
    std::vector<Button> options_;
    std::vector<std::string> descriptions_;
    Button continue_;
    float time_ = 0.0f;
};

}  // namespace game::ui
