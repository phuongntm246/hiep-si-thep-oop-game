#include "scenes/PauseScene.h"

#include "Draw.h"

#include <game/app/UiText.h>

namespace game::ui {

namespace {

constexpr float kWidth = 320.0f;
constexpr float kHeight = 54.0f;

app::Rect slot(int row) {
    return app::Rect{(app::kScreenWidth - kWidth) / 2.0f, 220.0f + 70.0f * static_cast<float>(row), kWidth, kHeight};
}

}  // namespace

PauseScene::PauseScene(app::SceneNavigator& nav, const SceneContext& ctx)
    : UiScene(nav, ctx.res),
      controller_(ctx.services, ctx.run, nav),
      resume_(app::text::kResume, slot(0), ButtonStyle::Primary),
      deck_(app::text::kViewDeck, slot(1)),
      settings_(app::text::kSettings, slot(2)),
      menu_(app::text::kBackToMenu, slot(3)),
      quit_(app::text::kQuit, slot(4), ButtonStyle::Danger),
      yes_("Xác nhận", app::Rect{app::kScreenWidth / 2.0f - 230.0f, 420.0f, 210.0f, kHeight}, ButtonStyle::Danger),
      no_(app::text::kCancel, app::Rect{app::kScreenWidth / 2.0f + 20.0f, 420.0f, 210.0f, kHeight}) {}

void PauseScene::handleInput(const app::InputSnapshot& input) {
    if (confirm_ != Confirm::None) {
        if (input.escPressed || clicked(no_, input)) {
            confirm_ = Confirm::None;
        } else if (clicked(yes_, input)) {
            if (confirm_ == Confirm::ToMenu) {
                controller_.quitToMenu();
            } else {
                controller_.quitGame();
            }
        }
        return;
    }
    if (input.escPressed || clicked(resume_, input)) {
        controller_.resume();
    } else if (clicked(deck_, input)) {
        controller_.openDeck();
    } else if (clicked(settings_, input)) {
        controller_.openSettings();
    } else if (clicked(menu_, input)) {
        confirm_ = Confirm::ToMenu;
    } else if (clicked(quit_, input)) {
        confirm_ = Confirm::Quit;
    }
}

void PauseScene::update(float /*dtSeconds*/) {}

void PauseScene::draw() const {
    draw::shadeScreen();
    if (confirm_ != Confirm::None) {
        draw::panel(app::Rect{app::kScreenWidth / 2.0f - 300.0f, 250.0f, 600.0f, 250.0f});
        draw::textCentered(res(), FontRole::Heading, confirm_ == Confirm::ToMenu ? app::text::kBackToMenu : app::text::kQuit,
                           Vector2{app::kScreenWidth / 2.0f, 296.0f}, theme::gold);
        draw::wrapped(res(), FontRole::Body, app::text::kLoseProgressWarning,
                      app::Rect{app::kScreenWidth / 2.0f - 260.0f, 336.0f, 520.0f, 60.0f}, theme::text, true);
        yes_.draw(res());
        no_.draw(res());
        return;
    }
    draw::panel(app::Rect{(app::kScreenWidth - 420.0f) / 2.0f, 110.0f, 420.0f, 480.0f});
    draw::textCentered(res(), FontRole::Title, app::text::kPause, Vector2{app::kScreenWidth / 2.0f, 160.0f},
                       theme::gold);
    resume_.draw(res());
    deck_.draw(res());
    settings_.draw(res());
    menu_.draw(res());
    quit_.draw(res());
}

}  // namespace game::ui
