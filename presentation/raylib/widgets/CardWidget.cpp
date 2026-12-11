#include "widgets/CardWidget.h"

#include "Draw.h"

#include <game/app/UiText.h>
#include <game/core/Card.h>

#include <string>

namespace game::ui {

namespace {

Color frameColor(core::CardType type) {
    switch (type) {
        case core::CardType::Attack:
            return Color{150, 52, 48, 255};
        case core::CardType::Skill:
            return Color{48, 96, 150, 255};
        case core::CardType::Power:
            return Color{112, 70, 150, 255};
    }
    return theme::button;
}

}  // namespace

bool CardWidget::handle(const app::InputSnapshot& input) {
    hovered_ = bounds().contains(input.mouse);
    return enabled() && hovered_ && input.leftPressed;
}

void CardWidget::draw(const ResourceCache& res) const {
    const app::Rect& b = bounds();
    const Rectangle r = draw::rl(b);
    const Color frame = frameColor(card_->type());
    DrawRectangleRounded(Rectangle{r.x + 3, r.y + 5, r.width, r.height}, 0.1f, 8, Color{0, 0, 0, 110});
    DrawRectangleRounded(r, 0.1f, 8, frame);
    const Rectangle inner{r.x + 6, r.y + 30, r.width - 12, r.height - 38};
    DrawRectangleRounded(inner, 0.08f, 6, Color{28, 28, 38, 255});
    const Color outline = highlighted_ ? theme::gold : (hovered_ ? theme::text : Color{0, 0, 0, 150});
    DrawRectangleRoundedLinesEx(r, 0.1f, 8, highlighted_ ? 4.0f : 2.0f, outline);

    // Title (pale green when upgraded, readable on red and blue frames), cost orb, type label, description.
    const Color titleColor = card_->isUpgraded() ? Color{180, 255, 170, 255} : theme::text;
    draw::textInBox(res, FontRole::Small, card_->title(), app::Rect{b.x + 22, b.y + 3, b.width - 26, 24}, titleColor);
    const Vector2 orb{r.x + 12, r.y + 12};
    DrawCircleV(orb, 15.0f, Color{30, 30, 40, 255});
    DrawCircleV(orb, 13.0f, playable_ ? theme::energy : theme::textDim);
    draw::textCentered(res, FontRole::Body, std::to_string(card_->cost()), orb, Color{30, 20, 10, 255});
    draw::textCentered(res, FontRole::Small, app::text::of(card_->type()),
                       Vector2{inner.x + inner.width / 2.0f, inner.y + 12}, theme::textDim);
    draw::wrapped(res, FontRole::Small, card_->description(),
                  app::Rect{inner.x + 4, inner.y + 30, inner.width - 8, inner.height - 34}, theme::text, true);

    if (!playable_) {
        DrawRectangleRounded(r, 0.1f, 8, Color{0, 0, 0, 120});
    }
}

}  // namespace game::ui
