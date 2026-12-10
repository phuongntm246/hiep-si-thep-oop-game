#include "widgets/Toast.h"

#include "Draw.h"

#include <algorithm>
#include <utility>

namespace game::ui {

void Toast::show(std::string message, Color color, float seconds) {
    message_ = std::move(message);
    color_ = color;
    remaining_ = seconds;
    total_ = seconds > 0.0f ? seconds : 1.0f;
}

void Toast::update(float dtSeconds) noexcept { remaining_ = std::max(0.0f, remaining_ - dtSeconds); }

void Toast::draw(const ResourceCache& res, float centerY) const {
    if (!visible()) {
        return;
    }
    const float alpha = std::min(1.0f, remaining_ / (total_ * 0.3f));
    const Vector2 size = draw::measure(res, FontRole::Body, message_);
    const Rectangle box{(app::kScreenWidth - size.x) / 2.0f - 24.0f, centerY - size.y / 2.0f - 12.0f, size.x + 48.0f,
                        size.y + 24.0f};
    DrawRectangleRounded(box, 0.4f, 8, Fade(Color{20, 18, 28, 255}, 0.92f * alpha));
    DrawRectangleRoundedLinesEx(box, 0.4f, 8, 2.0f, Fade(color_, alpha));
    draw::textCentered(res, FontRole::Body, message_, Vector2{app::kScreenWidth / 2.0f, centerY}, Fade(color_, alpha));
}

}  // namespace game::ui
