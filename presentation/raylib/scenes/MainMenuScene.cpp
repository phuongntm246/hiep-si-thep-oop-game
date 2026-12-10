#include "scenes/MainMenuScene.h"

#include "Draw.h"

#include <game/app/UiText.h>

#include <cmath>

namespace game::ui {

namespace {

constexpr float kButtonWidth = 340.0f;
constexpr float kButtonHeight = 58.0f;
constexpr float kButtonX = (app::kScreenWidth - kButtonWidth) / 2.0f;

app::Rect menuSlot(int row) { return app::Rect{kButtonX, 330.0f + 76.0f * static_cast<float>(row), kButtonWidth, kButtonHeight}; }

}  // namespace

MainMenuScene::MainMenuScene(app::SceneNavigator& nav, const SceneContext& ctx)
    : UiScene(nav, ctx.res),
      controller_(ctx.services, ctx.run, nav),
      newRun_(app::text::kNewRun, menuSlot(0), ButtonStyle::Primary),
      continue_(app::text::kContinue, menuSlot(1)),
      settings_(app::text::kSettings, menuSlot(2)),
      quit_(app::text::kQuit, menuSlot(3), ButtonStyle::Danger) {}

void MainMenuScene::refresh() {
    controller_.refresh();
    continue_.setEnabled(controller_.canContinue());
}

void MainMenuScene::onEnter() { refresh(); }

void MainMenuScene::onResume() { refresh(); }

void MainMenuScene::handleInput(const app::InputSnapshot& input) {
    if (clicked(newRun_, input)) {
        controller_.newRun();
    } else if (clicked(continue_, input)) {
        controller_.continueRun();
        continue_.setEnabled(controller_.canContinue());
    } else if (clicked(settings_, input)) {
        controller_.openSettings();
    } else if (clicked(quit_, input)) {
        controller_.quitGame();
    }
}

void MainMenuScene::update(float dtSeconds) { time_ += dtSeconds; }

void MainMenuScene::draw() const {
    draw::backgroundGradient();
    // Decorative embers drifting upwards.
    for (int i = 0; i < 40; ++i) {
        const float fi = static_cast<float>(i);
        const float x = std::fmod(fi * 97.0f + 13.0f, app::kScreenWidth);
        const float y = app::kScreenHeight - std::fmod(time_ * (18.0f + fi) + fi * 53.0f, app::kScreenHeight);
        DrawCircleV(Vector2{x + 8.0f * std::sin(time_ + fi), y}, 1.5f + std::fmod(fi, 3.0f),
                    Fade(theme::energy, 0.25f + 0.15f * std::sin(time_ * 2.0f + fi)));
    }
    draw::textCentered(res(), FontRole::Title, app::text::kGameTitle, Vector2{app::kScreenWidth / 2.0f, 170.0f},
                       theme::gold);
    draw::textCentered(res(), FontRole::Body, "Leo 10 tầng ngục tối bằng bộ bài của bạn",
                       Vector2{app::kScreenWidth / 2.0f, 235.0f}, theme::textDim);

    newRun_.draw(res());
    continue_.draw(res());
    settings_.draw(res());
    quit_.draw(res());

    if (!controller_.notice().empty()) {
        draw::wrapped(res(), FontRole::Small, controller_.notice(),
                      app::Rect{kButtonX - 160.0f, menuSlot(4).y + 6.0f, kButtonWidth + 320.0f, 60.0f}, theme::bad,
                      true);
    }
}

}  // namespace game::ui
