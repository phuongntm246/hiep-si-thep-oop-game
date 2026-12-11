#include "scenes/BattleScene.h"

#include "Draw.h"

#include <game/app/UiText.h>

namespace game::ui {

BattleScene::BattleScene(app::SceneNavigator& nav, const SceneContext& ctx)
    : UiScene(nav, ctx.res), controller_(ctx.services, ctx.run, nav), hud_(controller_, ctx.res) {}

void BattleScene::onEnter() { controller_.start(); }

void BattleScene::handleInput(const app::InputSnapshot& input) {
    hud_.setPointer(input.mouse);
    controller_.handleInput(input);
}

void BattleScene::update(float dtSeconds) {
    controller_.update(dtSeconds);
    hud_.update(dtSeconds);
    toast_.update(dtSeconds);
    if (const auto rejection = controller_.takeRejection()) {
        res().play(Sfx::Error);
        toast_.show(app::text::of(*rejection), theme::bad);
    }
    if (controller_.takeIgnoredDuringEnemyTurn()) {
        toast_.show(app::text::kWaitEnemyTurn, theme::textDim, 1.2f);
    }
}

void BattleScene::draw() const {
    hud_.draw();
    toast_.draw(res(), 420.0f);
}

}  // namespace game::ui
