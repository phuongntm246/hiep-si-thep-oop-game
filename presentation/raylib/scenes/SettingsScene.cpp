#include "scenes/SettingsScene.h"

#include "Draw.h"

#include <game/app/UiText.h>

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace game::ui {

namespace {

constexpr float kCenterX = app::kScreenWidth / 2.0f;
constexpr float kPanelWidth = 660.0f;
constexpr float kPanelX = (app::kScreenWidth - kPanelWidth) / 2.0f;
constexpr app::Rect kPanel{kPanelX, 92.0f, kPanelWidth, 536.0f};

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

std::vector<std::string> speedLabels(const std::vector<float>& speeds) {
    std::vector<std::string> labels;
    for (const float speed : speeds) {
        labels.push_back(speedLabel(speed));
    }
    return labels;
}

std::size_t indexOfSpeed(const std::vector<float>& speeds, float current) {
    for (std::size_t i = 0; i < speeds.size(); ++i) {
        if (std::fabs(speeds[i] - current) < 1e-4f) {
            return i;
        }
    }
    return speeds.size();
}

}  // namespace

SettingsScene::SettingsScene(app::SceneNavigator& nav, const SceneContext& ctx)
    : UiScene(nav, ctx.res),
      audio_(ctx.audio),
      controller_(ctx.services.settings, ctx.services.settingsStore, nav),
      volume_(app::text::kVolume, app::Rect{kPanelX + 70.0f, 270.0f, kPanelWidth - 230.0f, 14.0f}, 0.0f, 1.0f, 0.05f,
              ctx.services.settings.masterVolume()),
      speed_(speedLabels(controller_.animationSpeeds()), app::Rect{kPanelX + 70.0f, 388.0f, kPanelWidth - 140.0f, 54.0f},
             indexOfSpeed(controller_.animationSpeeds(), ctx.services.settings.animationSpeed())),
      save_(app::text::kSave, app::Rect{kPanelX + 70.0f, 540.0f, 240.0f, 54.0f}),
      back_(app::text::kBack, app::Rect{kPanelX + kPanelWidth - 310.0f, 540.0f, 240.0f, 54.0f}, ButtonStyle::Primary),
      clock_(&ctx.services.settings) {}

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
    if (speed_.handle(input)) {
        res().play(Sfx::Click);
        controller_.setAnimationSpeed(controller_.animationSpeeds()[speed_.selected()]);
        saved_ = false;
    }
    if (clicked(save_, input)) {
        saved_ = controller_.save();
    }
}

void SettingsScene::update(float dtSeconds) {
    clock_.tick(dtSeconds);
    save_.update(clock_.step());
    back_.update(clock_.step());
    // The controller is the source of truth: a refused speed snaps the control back.
    speed_.setSelected(indexOfSpeed(controller_.animationSpeeds(), controller_.current().animationSpeed()));
}

void SettingsScene::draw() const {
    const float in = decor::easeOutCubic(clock_.progress(0.0f, 0.25f));
    decor::dimOverlay(in);
    decor::framedPanel(kPanel, Color{196, 160, 84, 255});
    decor::icon(res(), decor::Icon::Gear, Vector2{kCenterX - 124.0f, 150.0f}, 16.0f, theme::gold);
    decor::titleText(res(), FontRole::Title, app::text::kSettings, Vector2{kCenterX + 18.0f, 148.0f}, Color{255, 220, 130, 255},
                     Color{255, 150, 40, 255});
    decor::divider(Vector2{kCenterX, 192.0f}, 200.0f, decor::alpha(theme::gold, 0.7f));

    volume_.draw(res());
    const int percent = static_cast<int>(std::lround(controller_.current().masterVolume() * 100.0f));
    const app::Rect tag{kPanelX + kPanelWidth - 150.0f, 256.0f, 80.0f, 40.0f};
    decor::plaque(tag, Color{12, 12, 20, 240}, Color{196, 160, 84, 200});
    draw::textInBox(res(), FontRole::Body, std::to_string(percent) + "%", tag, theme::gold);

    decor::shadowTextAt(res(), FontRole::Body, app::text::kAnimationSpeed, Vector2{kPanelX + 70.0f, 348.0f}, theme::text);
    speed_.draw(res());
    draw::text(res(), FontRole::Small, "Áp dụng cho mọi hiệu ứng chuyển động trong trò chơi", Vector2{kPanelX + 70.0f, 452.0f},
               theme::textDim);

    save_.draw(res());
    back_.draw(res());
    if (!controller_.message().empty()) {
        draw::textCentered(res(), FontRole::Body, controller_.message(), Vector2{kCenterX, 506.0f}, theme::bad);
    } else if (saved_) {
        decor::icon(res(), decor::Icon::Check, Vector2{kCenterX - 86.0f, 506.0f}, 8.0f, theme::good);
        draw::textCentered(res(), FontRole::Body, "Đã lưu cài đặt", Vector2{kCenterX + 6.0f, 506.0f}, theme::good);
    }
}

}  // namespace game::ui
