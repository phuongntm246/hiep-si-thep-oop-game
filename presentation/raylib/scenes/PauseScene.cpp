#include "scenes/PauseScene.h"

#include "Draw.h"

#include <game/app/UiText.h>

namespace game::ui {

namespace {

constexpr float kCenterX = app::kScreenWidth / 2.0f;
constexpr float kWidth = 320.0f;
constexpr float kHeight = 54.0f;

app::Rect slot(int row) {
    return app::Rect{(app::kScreenWidth - kWidth) / 2.0f, 228.0f + 68.0f * static_cast<float>(row), kWidth, kHeight};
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
      yes_("Xác nhận", app::Rect{kCenterX - 230.0f, 420.0f, 210.0f, kHeight}, ButtonStyle::Danger),
      no_(app::text::kCancel, app::Rect{kCenterX + 20.0f, 420.0f, 210.0f, kHeight}),
      clock_(&ctx.services.settings) {}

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

void PauseScene::update(float dtSeconds) {
    clock_.tick(dtSeconds);
    Button* const buttons[] = {&resume_, &deck_, &settings_, &menu_, &quit_};
    for (int i = 0; i < 5; ++i) {
        buttons[i]->setReveal(clock_.progress(0.08f + 0.05f * static_cast<float>(i), 0.28f));
        buttons[i]->update(clock_.step());
    }
    yes_.update(clock_.step());
    no_.update(clock_.step());
}

void PauseScene::draw() const {
    const float in = decor::easeOutCubic(clock_.progress(0.0f, 0.25f));
    decor::dimOverlay(in);
    if (confirm_ != Confirm::None) {
        decor::framedPanel(app::Rect{kCenterX - 300.0f, 236.0f, 600.0f, 270.0f}, theme::bad);
        const char* const title = confirm_ == Confirm::ToMenu ? app::text::kBackToMenu : app::text::kQuit;
        const float titleWidth = draw::measure(res(), FontRole::Heading, title).x;
        decor::icon(res(), decor::Icon::Warning, Vector2{kCenterX - titleWidth / 2.0f - 14.0f, 290.0f}, 13.0f, theme::bad);
        decor::shadowText(res(), FontRole::Heading, title, Vector2{kCenterX + 16.0f, 290.0f}, theme::gold);
        draw::wrapped(res(), FontRole::Body, app::text::kLoseProgressWarning,
                      app::Rect{kCenterX - 260.0f, 334.0f, 520.0f, 60.0f}, theme::text, true);
        yes_.draw(res());
        no_.draw(res());
        return;
    }
    decor::framedPanel(app::Rect{(app::kScreenWidth - 440.0f) / 2.0f, 104.0f + (1.0f - in) * 20.0f, 440.0f, 492.0f},
                       Color{196, 160, 84, 255}, in);
    decor::titleText(res(), FontRole::Title, app::text::kPause, Vector2{kCenterX, 160.0f},
                     decor::alpha(Color{255, 220, 130, 255}, in), Color{255, 150, 40, 255});
    decor::divider(Vector2{kCenterX, 202.0f}, 150.0f, decor::alpha(theme::gold, 0.7f * in));
    resume_.draw(res());
    deck_.draw(res());
    settings_.draw(res());
    menu_.draw(res());
    quit_.draw(res());
}

}  // namespace game::ui
