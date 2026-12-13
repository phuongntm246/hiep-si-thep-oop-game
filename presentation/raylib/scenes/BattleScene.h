#pragma once

#include "scenes/BattleHUDRenderer.h"
#include "scenes/UiScene.h"
#include "widgets/Toast.h"

#include <game/app/BattleController.h>

namespace game::ui {

// UC03/04/05 view. Owns the BattleController (which owns the battle) and the HUD that draws it; forwards
// raw input to the controller and shows rejected commands as a toast.
class BattleScene final : public UiScene {
public:
    BattleScene(app::SceneNavigator& nav, const SceneContext& ctx);

    void onEnter() override;
    void handleInput(const app::InputSnapshot& input) override;
    void update(float dtSeconds) override;
    void draw() const override;

private:
    const infra::GameSettings& settings_;  // association: live animation speed
    app::BattleController controller_;     // composition: the battle lives with the scene
    BattleHUDRenderer hud_;                // declared after controller_ -> destroyed first
    Toast toast_;
};

}  // namespace game::ui
