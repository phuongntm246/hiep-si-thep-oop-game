#include "scenes/SettingsScene.h"

#include "Draw.h"

#include <game/app/UiText.h>

#include <cmath>
#include <cstdio>
#include <string>

namespace game::ui {

namespace {

constexpr float kPanelWidth = 640.0f;
constexpr float kPanelX = (app::kScreenWidth - kPanelWidth) / 2.0f;

std::string speedLabel(float speed) {
    char buffer[16];
    std::snprintf(buffer, sizeof buffer, "%gx", static_cast<double>(speed));
    std::string label(buffer);
    for (char& c : label) {
        if (c == '.') {
            c = ',';  // Vietnamese decimal comma
        }
    }
    return label;
}

}  // namespace

SettingsScene::SettingsScene(app::SceneNavigator& nav, const SceneContext& ctx)
    : UiScene(nav, ctx.res),
      audio_(ctx.audio),
      controller_(ctx.services.settings, ctx.services.settingsStore, nav),
      volume_(app::text::kVolume, app::Rect{kPanelX + 60.0f, 250.0f, kPanelWidth - 200.0f, 14.0f}, 0.0f, 1.0f, 0.05f,
              ctx.services.settings.masterVolume()),
      save_(app::text::kSave, app::Rect{kPanelX + 60.0f, 500.0f, 240.0f, 54.0f}),
      back_(app::text::kBack, app::Rect{kPanelX + kPanelWidth - 300.0f, 500.0f, 240.0f, 54.0f}, ButtonStyle::Primary) {
    const auto& allowed = controller_.animationSpeeds();
    const float width = 140.0f;
    const float gap = 20.0f;
    const float total = static_cast<float>(allowed.size()) * width + static_cast<float>(allowed.size() - 1) * gap;
    for (std::size_t i = 0; i < allowed.size(); ++i) {
        speeds_.emplace_back(speedLabel(allowed[i]),
                             app::Rect{(app::kScreenWidth - total) / 2.0f + static_cast<float>(i) * (width + gap), 370.0f,
                                       width, 52.0f});
    }
}

void SettingsScene::handleInput(const app::InputSnapshot& input) {
    if (input.escPressed || clicked(back_, input)) {
        controller_.close();
        return;
    }
    const bool wasDragging = volume_.dragging();
    if (volume_.handle(input)) {
        controller_.setVolume(volume_.value());
        audio_.setMasterVolume(controller_.current().masterVolume());
        saved_ = false;
    }
    if (wasDragging && !volume_.dragging()) {
        res().play(Sfx::Click);  // audible preview of the new volume
    }
    const auto& allowed = controller_.animationSpeeds();
    for (std::size_t i = 0; i < speeds_.size(); ++i) {
        if (clicked(speeds_[i], input)) {
            controller_.setAnimationSpeed(allowed[i]);
            saved_ = false;
        }
    }
    if (clicked(save_, input)) {
        saved_ = controller_.save();
    }
}

void SettingsScene::update(float /*dtSeconds*/) {
    const auto& allowed = controller_.animationSpeeds();
    for (std::size_t i = 0; i < speeds_.size(); ++i) {
        speeds_[i].setSelected(std::fabs(allowed[i] - controller_.current().animationSpeed()) < 1e-4f);
    }
}

void SettingsScene::draw() const {
    draw::shadeScreen();
    draw::panel(app::Rect{kPanelX, 110.0f, kPanelWidth, 480.0f});
    draw::textCentered(res(), FontRole::Title, app::text::kSettings, Vector2{app::kScreenWidth / 2.0f, 160.0f},
                       theme::gold);
    volume_.draw(res());
    const int percent = static_cast<int>(std::lround(controller_.current().masterVolume() * 100.0f));
    draw::text(res(), FontRole::Body, std::to_string(percent) + "%",
               Vector2{kPanelX + kPanelWidth - 120.0f, 244.0f}, theme::text);
    draw::text(res(), FontRole::Body, app::text::kAnimationSpeed, Vector2{kPanelX + 60.0f, 330.0f}, theme::text);
    for (const Button& button : speeds_) {
        button.draw(res());
    }
    save_.draw(res());
    back_.draw(res());
    if (!controller_.message().empty()) {
        draw::textCentered(res(), FontRole::Body, controller_.message(), Vector2{app::kScreenWidth / 2.0f, 460.0f},
                           theme::bad);
    } else if (saved_) {
        draw::textCentered(res(), FontRole::Body, "Đã lưu cài đặt", Vector2{app::kScreenWidth / 2.0f, 460.0f},
                           theme::good);
    }
}

}  // namespace game::ui
