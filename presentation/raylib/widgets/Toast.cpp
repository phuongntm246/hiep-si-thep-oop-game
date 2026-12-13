#include "widgets/Toast.h"

#include "Draw.h"
#include "widgets/Decor.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace game::ui {

void Toast::show(std::string message, Color color, float seconds, bool shake) {
    message_ = std::move(message);
    color_ = color;
    remaining_ = seconds;
    total_ = seconds > 0.0f ? seconds : 1.0f;
    shake_ = shake;
}

void Toast::update(float dtSeconds) noexcept { remaining_ = std::max(0.0f, remaining_ - dtSeconds); }

void Toast::draw(const ResourceCache& res, float centerY) const {
    if (!visible()) {
        return;
    }
    const float age = total_ - remaining_;
    const float alpha = std::min(1.0f, remaining_ / (total_ * 0.3f));
    const float pop = decor::easeOutBack(age / 0.22f);
    const float jolt = shake_ && age < 0.4f ? 9.0f * std::sin(age * 60.0f) * (1.0f - age / 0.4f) : 0.0f;
    const Vector2 size = draw::measure(res, FontRole::Body, message_);
    const float width = size.x + 76.0f;
    const float height = size.y + 26.0f;
    const float centerX = app::kScreenWidth / 2.0f + jolt;
    const float y = centerY + (1.0f - pop) * 18.0f;
    const Rectangle box{centerX - width / 2.0f, y - height / 2.0f, width, height};
    DrawRectangleRounded(Rectangle{box.x + 2.0f, box.y + 5.0f, box.width, box.height}, 0.5f, 8, Fade(BLACK, 0.45f * alpha));
    DrawRectangleRounded(box, 0.5f, 8, Fade(Color{16, 14, 24, 255}, 0.95f * alpha));
    DrawRectangleRoundedLinesEx(box, 0.5f, 8, 2.0f, Fade(color_, alpha));
    DrawCircleV(Vector2{box.x + 24.0f, y}, 7.0f, Fade(color_, alpha));
    DrawCircleV(Vector2{box.x + 24.0f, y}, 3.0f, Fade(Color{16, 14, 24, 255}, alpha));
    draw::textCentered(res, FontRole::Body, message_, Vector2{centerX + 14.0f, y - 1.0f}, Fade(color_, alpha));
}

}  // namespace game::ui
