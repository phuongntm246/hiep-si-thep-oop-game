#pragma once

#include "scenes/UiScene.h"
#include "widgets/Decor.h"

#include <game/app/PauseController.h>

namespace game::ui {

// F1.1.2 overlay: the scene below is drawn but frozen. Leaving the run asks for confirmation because
// progress since the last auto-save is lost.
class PauseScene final : public UiScene {
public:
    PauseScene(app::SceneNavigator& nav, const SceneContext& ctx);

    void handleInput(const app::InputSnapshot& input) override;
    void update(float dtSeconds) override;
    void draw() const override;
    bool isOverlay() const override { return true; }

private:
    enum class Confirm { None, ToMenu, Quit };

    app::PauseController controller_;
    Button resume_;
    Button deck_;
    Button settings_;
    Button menu_;
    Button quit_;
    Button yes_;
    Button no_;
    Confirm confirm_ = Confirm::None;
    decor::AnimClock clock_;
};

}  // namespace game::ui
