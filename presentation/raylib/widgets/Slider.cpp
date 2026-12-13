#include "widgets/Slider.h"

#include "Draw.h"
#include "widgets/Decor.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace game::ui {

Slider::Slider(std::string label, const app::Rect& track, float min, float max, float step, float value)
    : Widget(track), label_(std::move(label)), min_(min), max_(max), step_(step), value_(min) {
    setValue(value);
}

void Slider::setValue(float value) noexcept {
    float v = std::clamp(value, min_, max_);
    if (step_ > 0.0f) {
        v = min_ + std::round((v - min_) / step_) * step_;
    }
    value_ = std::clamp(v, min_, max_);
}

float Slider::valueAt(float mouseX) const noexcept {
    const app::Rect& r = bounds();
    const float t = r.width > 0.0f ? (mouseX - r.x) / r.width : 0.0f;
    return min_ + std::clamp(t, 0.0f, 1.0f) * (max_ - min_);
}

bool Slider::handle(const app::InputSnapshot& input) {
    const app::Rect& r = bounds();
    const app::Rect grab{r.x - 12.0f, r.y - 14.0f, r.width + 24.0f, r.height + 28.0f};
    hovered_ = grab.contains(input.mouse);
    if (!enabled()) {
        dragging_ = false;
        return false;
    }
    if (input.leftPressed && hovered_) {
        dragging_ = true;
    }
    if (!input.leftDown) {
        dragging_ = false;
    }
    if (dragging_) {
        const float before = value_;
        setValue(valueAt(input.mouse.x));
        return value_ != before || input.leftPressed;
    }
    return false;
}

void Slider::draw(const ResourceCache& res) const {
    const app::Rect& r = bounds();
    decor::shadowTextAt(res, FontRole::Body, label_, Vector2{r.x, r.y - 40.0f}, theme::text);
    const float t = max_ > min_ ? (value_ - min_) / (max_ - min_) : 0.0f;
    const Color fill = enabled() ? theme::gold : theme::textDim;
    DrawRectangleRounded(Rectangle{r.x - 2.0f, r.y - 2.0f, r.width + 4.0f, r.height + 4.0f}, 1.0f, 8, Color{8, 8, 14, 255});
    DrawRectangleRounded(draw::rl(r), 1.0f, 8, Color{44, 46, 66, 255});
    if (t > 0.0f) {
        DrawRectangleRounded(Rectangle{r.x, r.y, std::max(r.height, r.width * t), r.height}, 1.0f, 8, fill);
    }
    // Tick marks every 25% help the eye judge the value.
    for (int i = 1; i < 4; ++i) {
        const float x = r.x + r.width * 0.25f * static_cast<float>(i);
        DrawRectangleV(Vector2{x - 1.0f, r.y + r.height + 6.0f}, Vector2{2.0f, 5.0f}, Color{120, 124, 150, 160});
    }
    const Vector2 knob{r.x + r.width * t, r.y + r.height / 2.0f};
    const bool active = hovered_ || dragging_;
    if (active) {
        decor::glow(knob, 30.0f, decor::alpha(fill, 0.45f));
    }
    DrawCircleV(Vector2{knob.x, knob.y + 2.0f}, active ? 15.0f : 13.0f, Color{0, 0, 0, 120});
    DrawCircleV(knob, active ? 14.0f : 12.0f, Color{250, 244, 226, 255});
    DrawCircleV(knob, active ? 7.0f : 6.0f, fill);
}

}  // namespace game::ui
