#include "scenes/ErrorScene.h"

#include "Draw.h"

#include <game/app/SceneNavigator.h>
#include <game/app/UiText.h>

#include <utility>

namespace game::ui {

ErrorScene::ErrorScene(app::SceneNavigator& nav, const ResourceCache& res, std::string details)
    : Scene(nav),
      res_(res),
      details_(std::move(details)),
      quit_(app::text::kQuit, app::Rect{app::kScreenWidth / 2.0f - 120.0f, 600.0f, 240.0f, 56.0f}, ButtonStyle::Danger) {}

void ErrorScene::handleInput(const app::InputSnapshot& input) {
    if (quit_.handle(input) || input.escPressed) {
        nav().quit();
    }
}

void ErrorScene::update(float /*dtSeconds*/) {}

void ErrorScene::draw() const {
    draw::backgroundGradient();
    draw::textCentered(res_, FontRole::Title, app::text::kDataLoadError, Vector2{app::kScreenWidth / 2.0f, 150.0f},
                       theme::bad);
    draw::panel(app::Rect{160.0f, 220.0f, 960.0f, 340.0f});
    draw::wrapped(res_, FontRole::Body, details_, app::Rect{190.0f, 245.0f, 900.0f, 300.0f}, theme::text, false);
    quit_.draw(res_);
}

std::unique_ptr<app::Scene> ErrorSceneFactory::create(app::SceneId /*id*/, app::SceneNavigator& nav) {
    return std::make_unique<ErrorScene>(nav, res_, details_);
}

}  // namespace game::ui
