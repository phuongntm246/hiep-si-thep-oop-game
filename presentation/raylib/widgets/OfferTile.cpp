#include "widgets/OfferTile.h"

#include "Draw.h"

#include <game/app/UiText.h>

#include <utility>

namespace game::ui {

OfferTile::OfferTile(Content content, const app::Rect& bounds) : Widget(bounds), content_(std::move(content)) {}

void OfferTile::setContent(Content content) { content_ = std::move(content); }

bool OfferTile::handle(const app::InputSnapshot& input) {
    hovered_ = bounds().contains(input.mouse);
    return enabled() && !content_.sold && hovered_ && input.leftPressed;
}

void OfferTile::draw(const ResourceCache& res) const {
    const app::Rect& b = bounds();
    const bool active = enabled() && !content_.sold;
    draw::panel(b, active && hovered_ ? Color{52, 54, 80, 245} : theme::panel,
                active && hovered_ ? theme::gold : theme::panelBorder);
    DrawRectangle(static_cast<int>(b.x + 10), static_cast<int>(b.y + 10), 6, 24, content_.accent);
    draw::text(res, FontRole::Small, content_.kind, Vector2{b.x + 24, b.y + 12}, theme::textDim);
    draw::wrapped(res, FontRole::Body, content_.name, app::Rect{b.x + 12, b.y + 38, b.width - 24, 50}, theme::text,
                  false);
    draw::wrapped(res, FontRole::Small, content_.description, app::Rect{b.x + 12, b.y + 66, b.width - 24, b.height - 100},
                  theme::textDim, false);
    const std::string price = std::to_string(content_.price) + " " + app::text::kGold;
    draw::text(res, FontRole::Body, price, Vector2{b.x + 12, b.y + b.height - 34},
               content_.affordable || content_.sold ? theme::gold : theme::bad);
    if (content_.sold) {
        DrawRectangleRounded(draw::rl(b), 0.08f, 8, Color{0, 0, 0, 150});
        draw::textInBox(res, FontRole::Heading, content_.soldLabel, b, theme::bad);
    }
}

}  // namespace game::ui
