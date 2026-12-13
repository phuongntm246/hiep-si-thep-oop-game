#include "widgets/ChoiceCard.h"

#include "Draw.h"

#include <algorithm>
#include <utility>

namespace game::ui {

ChoiceCard::ChoiceCard(Content content, const app::Rect& bounds) : Widget(bounds), content_(std::move(content)) {}

void ChoiceCard::setContent(Content content) { content_ = std::move(content); }

bool ChoiceCard::handle(const app::InputSnapshot& input) {
    hovered_ = reveal_ > 0.6f && bounds().contains(input.mouse);
    return enabled() && hovered_ && input.leftPressed;
}

void ChoiceCard::update(float dtSeconds) {
    const float target = hovered_ && enabled() ? 1.0f : 0.0f;
    lift_ += (target - lift_) * std::min(1.0f, dtSeconds * 12.0f);
}

void ChoiceCard::draw(const ResourceCache& res) const {
    const float shown = decor::easeOutBack(reveal_);
    if (reveal_ <= 0.01f) {
        return;
    }
    const float fade = decor::clamp01(reveal_ * 2.0f);
    const bool active = enabled();
    app::Rect b = decor::scaled(bounds(), 1.0f + 0.03f * lift_);
    b.y += (1.0f - shown) * 60.0f - 8.0f * lift_;
    const Color accent = active ? content_.accent : Color{110, 110, 122, 255};
    if (active && (lift_ > 0.02f || selected_)) {
        const float g = std::max(lift_, selected_ ? 1.0f : 0.0f);
        decor::glow(Vector2{b.x + b.width / 2.0f, b.y + b.height / 2.0f}, b.width * 0.8f, decor::alpha(accent, 0.22f * g));
    }
    decor::framedPanel(b, selected_ ? theme::gold : accent, fade);
    const float cx = b.x + b.width / 2.0f;
    // Medallion with the option's painting, or its icon.
    const Vector2 medal{cx, b.y + 78.0f};
    DrawCircleV(medal, 50.0f, decor::alpha(Color{10, 10, 18, 255}, fade));
    DrawCircleV(medal, 45.0f, decor::alpha(decor::mix(accent, Color{20, 20, 30, 255}, 0.72f), fade));
    const Texture2D* picture = content_.artName.empty() ? nullptr : res.art(content_.artName);
    if (picture != nullptr) {
        draw::picture(*picture, medal, 96.0f, decor::alpha(active ? WHITE : Color{150, 150, 160, 255}, fade));
    }
    DrawRing(medal, 45.0f, 49.0f, 0.0f, 360.0f, 40, decor::alpha(accent, fade));
    if (picture == nullptr) {
        decor::icon(res, content_.icon, medal, 26.0f, decor::alpha(accent, fade));
    }

    decor::shadowText(res, FontRole::Heading, content_.title, Vector2{cx, b.y + 158.0f},
                      decor::alpha(active ? theme::text : theme::textDim, fade));
    decor::divider(Vector2{cx, b.y + 182.0f}, b.width * 0.32f, decor::alpha(accent, 0.8f * fade));
    draw::wrapped(res, FontRole::Small, content_.body, app::Rect{b.x + 22.0f, b.y + 198.0f, b.width - 44.0f, 70.0f},
                  decor::alpha(active ? theme::text : theme::textDim, fade), true);
    const std::string& footer = active ? content_.footer : content_.disabledReason;
    if (!footer.empty() && !selected_) {
        const app::Rect tag{b.x + 24.0f, b.y + b.height - 58.0f, b.width - 48.0f, 36.0f};
        decor::plaque(tag, decor::alpha(Color{10, 10, 18, 230}, fade), decor::alpha(active ? accent : theme::bad, 0.8f * fade));
        draw::textInBox(res, FontRole::Small, footer, tag, decor::alpha(active ? accent : theme::bad, fade));
    }
    if (!active) {
        DrawRectangleRounded(draw::rl(b), 0.08f, 8, decor::alpha(Color{0, 0, 0, 90}, fade));
    }
    if (selected_) {
        decor::icon(res, decor::Icon::Check, Vector2{b.x + b.width - 36.0f, b.y + 36.0f}, 14.0f, decor::alpha(theme::good, fade));
    }
}

}  // namespace game::ui
