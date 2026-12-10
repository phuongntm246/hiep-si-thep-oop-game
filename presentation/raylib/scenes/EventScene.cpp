#include "scenes/EventScene.h"

#include "Draw.h"
#include "scenes/RunStatusBar.h"

#include <game/app/UiText.h>

#include <cmath>

namespace game::ui {

namespace {

constexpr float kOptionWidth = 420.0f;
constexpr float kOptionHeight = 60.0f;

void drawChest(Vector2 c, bool open, float time) {
    if (open) {
        DrawCircleV(Vector2{c.x, c.y - 30}, 70.0f + 6.0f * std::sin(time * 4.0f), Fade(theme::gold, 0.18f));
    }
    DrawRectangleRounded(Rectangle{c.x - 90, c.y - 40, 180, 90}, 0.12f, 6, Color{120, 72, 36, 255});
    DrawRectangle(static_cast<int>(c.x - 90), static_cast<int>(c.y - 6), 180, 10, Color{200, 160, 60, 255});
    const float lidY = open ? c.y - 120 : c.y - 80;
    DrawRectangleRounded(Rectangle{c.x - 94, lidY, 188, 44}, 0.4f, 6, Color{140, 86, 44, 255});
    DrawRectangle(static_cast<int>(c.x - 12), static_cast<int>(c.y - 26), 24, 30, Color{220, 180, 70, 255});
}

}  // namespace

EventScene::EventScene(app::SceneNavigator& nav, const SceneContext& ctx)
    : UiScene(nav, ctx.res),
      run_(ctx.run),
      controller_(ctx.services, ctx.run, nav),
      descriptions_(controller_.optionDescriptions()),
      continue_(app::text::kNext, app::Rect{app::kScreenWidth / 2.0f - 140.0f, 630.0f, 280.0f, 58.0f},
                ButtonStyle::Primary) {
    const std::vector<std::string> labels = controller_.optionLabels();
    for (std::size_t i = 0; i < labels.size(); ++i) {
        options_.emplace_back(labels[i],
                              app::Rect{(app::kScreenWidth - kOptionWidth) / 2.0f, 400.0f + static_cast<float>(i) * 100.0f,
                                        kOptionWidth, kOptionHeight});
    }
}

void EventScene::handleInput(const app::InputSnapshot& input) {
    if (input.escPressed) {
        controller_.openPause();
        return;
    }
    if (controller_.decided()) {
        if (clicked(continue_, input) || input.enterPressed) {
            controller_.continueToMap();
        }
        return;
    }
    for (std::size_t i = 0; i < options_.size(); ++i) {
        if (clicked(options_[i], input) && controller_.choose(i)) {
            res().play(Sfx::Buy);
            return;
        }
    }
}

void EventScene::update(float dtSeconds) {
    time_ += dtSeconds;
    for (std::size_t i = 0; i < options_.size(); ++i) {
        options_[i].setEnabled(!controller_.decided());
        options_[i].setSelected(controller_.chosenIndex() == i);
    }
}

void EventScene::draw() const {
    draw::backgroundGradient();
    drawRunStatusBar(res(), run_.session());
    draw::textCentered(res(), FontRole::Small, app::text::kEvent, Vector2{app::kScreenWidth / 2.0f, 86.0f},
                       theme::textDim);
    draw::textCentered(res(), FontRole::Title, controller_.title(), Vector2{app::kScreenWidth / 2.0f, 130.0f},
                       theme::gold);
    drawChest(Vector2{app::kScreenWidth / 2.0f, 300.0f}, controller_.decided(), time_);
    draw::textCentered(res(), FontRole::Body, "Chọn một phần thưởng:", Vector2{app::kScreenWidth / 2.0f, 375.0f},
                       theme::text);
    for (std::size_t i = 0; i < options_.size(); ++i) {
        options_[i].draw(res());
        if (i < descriptions_.size() && !descriptions_[i].empty()) {
            const app::Rect& b = options_[i].bounds();
            draw::wrapped(res(), FontRole::Small, descriptions_[i], app::Rect{b.x - 60.0f, b.y + b.height + 4.0f,
                                                                                 b.width + 120.0f, 34.0f},
                          theme::textDim, true);
        }
    }
    if (controller_.decided()) {
        continue_.draw(res());
    }
}

}  // namespace game::ui
