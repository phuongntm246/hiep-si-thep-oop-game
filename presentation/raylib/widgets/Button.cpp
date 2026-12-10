#include "widgets/Button.h"

#include "Draw.h"

namespace game::ui {

Button::Button(std::string label, const app::Rect& bounds, ButtonStyle style)
    : Widget(bounds), label_(std::move(label)), style_(style) {}

bool Button::handle(const app::InputSnapshot& input) {
    hovered_ = bounds().contains(input.mouse);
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

void Button::draw(const ResourceCache& res) const {
    Color fill = theme::button;
    if (style_ == ButtonStyle::Primary) {
        fill = Color{120, 84, 190, 255};
    } else if (style_ == ButtonStyle::Danger) {
        fill = Color{150, 60, 60, 255};
    }
    if (!enabled()) {
        fill = theme::buttonDisabled;
    } else if (hovered_ || selected_) {
        fill = ColorBrightness(fill, 0.25f);
    }
    const Rectangle r = draw::rl(bounds());
    const Rectangle pressed = armed_ && hovered_ ? Rectangle{r.x + 1, r.y + 2, r.width, r.height} : r;
    DrawRectangleRounded(Rectangle{r.x + 2, r.y + 4, r.width, r.height}, 0.25f, 8, Color{0, 0, 0, 90});
    DrawRectangleRounded(pressed, 0.25f, 8, fill);
    DrawRectangleRoundedLinesEx(pressed, 0.25f, 8, selected_ ? 3.0f : 1.5f,
                                selected_ ? theme::gold : Color{255, 255, 255, 60});
    draw::textCentered(res, FontRole::Body, label_,
                       Vector2{pressed.x + pressed.width / 2.0f, pressed.y + pressed.height / 2.0f},
                       enabled() ? theme::text : theme::textDim);
}

}  // namespace game::ui
