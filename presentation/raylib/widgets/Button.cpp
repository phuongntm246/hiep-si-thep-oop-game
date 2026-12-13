#include "widgets/Button.h"

#include "Draw.h"
#include "widgets/Decor.h"

#include <algorithm>

namespace game::ui {

namespace {

struct Skin {
    Color top;
    Color bottom;
    Color rim;
    Color glow;
};

Skin skinOf(ButtonStyle style) {
    switch (style) {
        case ButtonStyle::Normal:
            return {Color{70, 76, 112, 255}, Color{40, 43, 68, 255}, Color{150, 158, 210, 255}, Color{130, 150, 255, 255}};
        case ButtonStyle::Primary:
            return {Color{214, 158, 62, 255}, Color{142, 84, 28, 255}, Color{255, 226, 150, 255}, Color{255, 190, 80, 255}};
        case ButtonStyle::Danger:
            return {Color{172, 62, 62, 255}, Color{98, 30, 36, 255}, Color{240, 150, 140, 255}, Color{255, 90, 80, 255}};
    }
    return {theme::button, theme::button, theme::panelBorder, theme::accent};
}

}  // namespace

Button::Button(std::string label, const app::Rect& bounds, ButtonStyle style)
    : Widget(bounds), label_(std::move(label)), style_(style) {}

bool Button::handle(const app::InputSnapshot& input) {
    mouse_ = input.mouse;
    hovered_ = reveal_ > 0.6f && bounds().contains(input.mouse);
    if (!enabled()) {
        armed_ = false;
        return false;
    }
    if (input.leftPressed && hovered_) {
        armed_ = true;
    }
    if (input.leftReleased) {
        const bool fired = armed_ && hovered_;
        armed_ = false;
        return fired;
    }
    return false;
}

void Button::update(float dtSeconds) {
    const float target = hovered_ && enabled() ? 1.0f : 0.0f;
    hoverGlow_ += (target - hoverGlow_) * std::min(1.0f, dtSeconds * 14.0f);
}

void Button::draw(const ResourceCache& res) const {
    const float shown = decor::easeOutCubic(reveal_);
    if (shown <= 0.01f) {
        return;
    }
    const bool pressed = armed_ && hovered_;
    const Skin skin = skinOf(style_);
    const float scale = 1.0f + 0.04f * hoverGlow_ - (pressed ? 0.035f : 0.0f);
    app::Rect box = decor::scaled(bounds(), scale);
    box.y += (1.0f - shown) * 26.0f + (pressed ? 2.0f : 0.0f);
    const Rectangle r = draw::rl(box);
    const float round = 0.32f;

    if (enabled() && (hoverGlow_ > 0.02f || selected_)) {
        const float g = std::max(hoverGlow_, selected_ ? 0.7f : 0.0f);
        for (int i = 3; i >= 1; --i) {
            const float grow = static_cast<float>(i) * 4.0f;
            DrawRectangleRounded(Rectangle{r.x - grow, r.y - grow, r.width + 2.0f * grow, r.height + 2.0f * grow}, round, 10,
                                 decor::alpha(skin.glow, 0.10f * g * shown));
        }
    }
    DrawRectangleRounded(Rectangle{r.x + 2.0f, r.y + 5.0f, r.width, r.height}, round, 10,
                         decor::alpha(Color{0, 0, 0, 120}, shown));
    Color top = skin.top;
    Color bottom = skin.bottom;
    if (!enabled()) {
        top = Color{58, 58, 68, 255};
        bottom = Color{38, 38, 46, 255};
    } else {
        top = ColorBrightness(top, 0.16f * hoverGlow_);
        bottom = ColorBrightness(bottom, 0.12f * hoverGlow_);
    }
    draw::gradientRounded(box, round * box.height / 2.0f, decor::alpha(top, shown), decor::alpha(bottom, shown));
    DrawRectangleRounded(Rectangle{r.x + 8.0f, r.y + 4.0f, r.width - 16.0f, 3.0f}, 1.0f, 4,
                         decor::alpha(Color{255, 255, 255, 46}, enabled() ? shown : 0.3f * shown));
    const Color rim = !enabled() ? Color{90, 90, 104, 255} : (selected_ ? theme::gold : skin.rim);
    DrawRectangleRoundedLinesEx(r, round, 10, selected_ ? 3.0f : 1.5f,
                                decor::alpha(rim, (0.55f + 0.45f * hoverGlow_) * shown));

    const Vector2 center{r.x + r.width / 2.0f, r.y + r.height / 2.0f - 1.0f};
    decor::shadowText(res, FontRole::Body, label_, center,
                      decor::alpha(enabled() ? Color{255, 250, 236, 255} : theme::textDim, shown));
    if (!enabled()) {
        decor::icon(res, decor::Icon::Lock, Vector2{r.x + 24.0f, center.y + 1.0f}, 8.0f, decor::alpha(theme::textDim, shown));
        if (hovered_ && !disabledReason_.empty()) {
            draw::tooltip(res, "", disabledReason_, mouse_);
        }
    }
}

}  // namespace game::ui
