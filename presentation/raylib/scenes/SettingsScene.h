#pragma once

#include "scenes/UiScene.h"
#include "widgets/Decor.h"
#include "widgets/SegmentedControl.h"
#include "widgets/Slider.h"

#include <game/app/SettingsController.h>

namespace game::ui {

// F1.1.3 overlay: master volume slider + animation speed choice (allowed speeds from data); persisted to
// settings.json by the controller. ESC / "Quay lại" saves and closes.
class SettingsScene final : public UiScene {
public:
    SettingsScene(app::SceneNavigator& nav, const SceneContext& ctx);

    void handleInput(const app::InputSnapshot& input) override;
    void update(float dtSeconds) override;
    void draw() const override;
    bool isOverlay() const override { return true; }

private:
    AudioDevice& audio_;  // association: live volume preview
    app::SettingsController controller_;
    Slider volume_;
    SegmentedControl speed_;  // one segment per allowed speed, same order as the controller's list
    Button save_;
    Button back_;
    bool saved_ = false;
    decor::AnimClock clock_;
};

}  // namespace game::ui
