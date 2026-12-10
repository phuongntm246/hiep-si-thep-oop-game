#include "widgets/Slider.h"

#include "Draw.h"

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
    draw::text(res, FontRole::Body, label_, Vector2{r.x, r.y - 34.0f}, theme::text);
    const float t = max_ > min_ ? (value_ - min_) / (max_ - min_) : 0.0f;
    DrawRectangleRounded(draw::rl(r), 1.0f, 8, theme::buttonDisabled);
    DrawRectangleRounded(Rectangle{r.x, r.y, r.width * t, r.height}, 1.0f, 8, enabled() ? theme::accent : theme::textDim);
    const Vector2 knob{r.x + r.width * t, r.y + r.height / 2.0f};
    DrawCircleV(knob, hovered_ || dragging_ ? 13.0f : 11.0f, theme::text);
    DrawCircleV(knob, 6.0f, theme::accent);
}

}  // namespace game::ui
