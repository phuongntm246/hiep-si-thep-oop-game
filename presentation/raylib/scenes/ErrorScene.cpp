#include "scenes/ErrorScene.h"

#include "Draw.h"

#include <game/app/SceneNavigator.h>
#include <game/app/UiText.h>

#include <utility>

namespace game::ui {

namespace {

constexpr float kCenterX = app::kScreenWidth / 2.0f;

}  // namespace

ErrorScene::ErrorScene(app::SceneNavigator& nav, const ResourceCache& res, std::string details)
    : UiScene(nav, res),
      details_(std::move(details)),
      quit_(app::text::kQuit, app::Rect{kCenterX - 120.0f, 530.0f, 240.0f, 56.0f}, ButtonStyle::Danger) {}

void ErrorScene::handleInput(const app::InputSnapshot& input) {
    if (clicked(quit_, input) || input.escPressed) {
        nav().quit();
    }
}

void ErrorScene::update(float dtSeconds) {
    clock_.tick(dtSeconds);
    quit_.update(clock_.step());
}

void ErrorScene::draw() const {
    decor::backdrop(decor::Mood::Defeat, clock_.time());
    decor::glow(Vector2{kCenterX, 86.0f}, 90.0f, decor::alpha(theme::bad, 0.3f));
    decor::icon(res(), decor::Icon::Warning, Vector2{kCenterX, 84.0f}, 34.0f, theme::bad);
    decor::titleText(res(), FontRole::Title, app::text::kDataLoadError, Vector2{kCenterX, 166.0f}, Color{250, 130, 120, 255},
                     Color{200, 30, 40, 255});
    const app::Rect box{150.0f, 222.0f, 980.0f, 270.0f};
    decor::framedPanel(box, Color{190, 90, 90, 255});
    draw::text(res(), FontRole::Small, "Chi tiết lỗi", Vector2{box.x + 32.0f, box.y + 22.0f}, theme::textDim);
    draw::wrapped(res(), FontRole::Body, details_, app::Rect{box.x + 32.0f, box.y + 52.0f, box.width - 64.0f, box.height - 70.0f},
                  theme::text, false);
    quit_.draw(res());
    decor::sceneFade(clock_.progress(0.0f, 0.35f));
}

std::unique_ptr<app::Scene> ErrorSceneFactory::create(app::SceneId /*id*/, app::SceneNavigator& nav) {
    return std::make_unique<ErrorScene>(nav, res_, details_);
}

}  // namespace game::ui
