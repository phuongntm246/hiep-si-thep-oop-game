#pragma once

#include "scenes/UiScene.h"
#include "widgets/ChoiceCard.h"
#include "widgets/Decor.h"

#include <game/app/EventController.h>

#include <vector>

namespace game::core {
class IContentCatalog;
}

namespace game::ui {

// UC08 treasure event view: one large choice card per option (relic / gold), then "Tiếp tục".
class EventScene final : public UiScene {
public:
    EventScene(app::SceneNavigator& nav, const SceneContext& ctx);

    void handleInput(const app::InputSnapshot& input) override;
    void update(float dtSeconds) override;
    void draw() const override;

private:
    const app::ActiveRun& run_;  // read-only: status bar
    const core::IContentCatalog& catalog_;
    app::EventController controller_;
    std::vector<ChoiceCard> options_;
    Button continue_;
    app::Vec2 mouse_{};
    float openedAt_ = -1.0f;  // clock time of the choice (lid animation)
    decor::AnimClock clock_;
};

}  // namespace game::ui
