#pragma once

#include "scenes/UiScene.h"
#include "widgets/Decor.h"

#include <game/app/MainMenuController.h>

namespace game::ui {

// UC01 view: New run / Continue (disabled + notice when save.json is missing or corrupt) / Settings / Quit.
class MainMenuScene final : public UiScene {
public:
    MainMenuScene(app::SceneNavigator& nav, const SceneContext& ctx);

    void onEnter() override;
    void onResume() override;
    void handleInput(const app::InputSnapshot& input) override;
    void update(float dtSeconds) override;
    void draw() const override;

private:
    void refresh();

    app::MainMenuController controller_;
    Button newRun_;
    Button continue_;
    Button settings_;
    Button quit_;
    decor::AnimClock clock_;
};

}  // namespace game::ui
