#pragma once

#include "scenes/UiScene.h"
#include "widgets/Decor.h"

#include <game/app/RewardController.h>

#include <vector>

namespace game::ui {

// UC06 view: reward panel after a won battle (gold, pick 1 of 3 cards or skip, elite relic), or the run
// summary after a defeat / the boss (floors, kills, score, deck).
class ResultScene final : public UiScene {
public:
    ResultScene(app::SceneNavigator& nav, const SceneContext& ctx);

    void onEnter() override;
    void handleInput(const app::InputSnapshot& input) override;
    void update(float dtSeconds) override;
    void draw() const override;

private:
    app::Rect choiceRect(std::size_t index) const;
    float dealt(std::size_t index) const;  // 0..1 deal-in progress of a reward card
    void drawReward() const;
    void drawSummary() const;

    app::RewardController controller_;
    Button skip_;
    Button confirm_;
    Button menu_;
    app::Vec2 mouse_{};
    std::vector<float> hover_;  // eased 0..1 hover per reward card
    decor::AnimClock clock_;
};

}  // namespace game::ui
