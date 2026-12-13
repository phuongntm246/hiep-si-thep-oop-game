#include "widgets/OfferTile.h"

#include "Draw.h"
#include "widgets/CardWidget.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace game::ui {

namespace {

constexpr float kTagHeight = 34.0f;

}  // namespace

OfferTile::OfferTile(Content content, const app::Rect& bounds) : Widget(bounds), content_(std::move(content)) {}

void OfferTile::setContent(Content content) { content_ = std::move(content); }

bool OfferTile::handle(const app::InputSnapshot& input) {
    hovered_ = bounds().contains(input.mouse);
    return enabled() && !content_.sold && hovered_ && input.leftPressed;
}

void OfferTile::update(float dtSeconds) {
    const bool active = enabled() && !content_.sold;
    lift_ += ((hovered_ && active ? 1.0f : 0.0f) - lift_) * std::min(1.0f, dtSeconds * 12.0f);
    shake_ = std::max(0.0f, shake_ - dtSeconds * 2.6f);
}

void OfferTile::drawPriceTag(const ResourceCache& res, const app::Rect& tag) const {
    const bool red = !content_.affordable && !content_.sold;
    const Color ink = red ? theme::bad : theme::gold;
    decor::plaque(tag, Color{12, 12, 20, 240}, decor::alpha(ink, 0.9f));
    const std::string price = std::to_string(content_.price);
    const Vector2 size = draw::measure(res, FontRole::Body, price);
    const float total = size.x + 26.0f;
    const float left = tag.x + (tag.width - total) / 2.0f;
    decor::icon(res, decor::Icon::Coin, Vector2{left + 9.0f, tag.y + tag.height / 2.0f}, 9.0f,
                red ? Color{150, 120, 90, 255} : theme::gold);
    draw::text(res, FontRole::Body, price, Vector2{left + 26.0f, tag.y + (tag.height - size.y) / 2.0f - 1.0f}, ink);
}

void OfferTile::draw(const ResourceCache& res) const {
    if (reveal_ <= 0.01f) {
        return;
    }
    const float shown = decor::easeOutBack(reveal_);
    const bool active = enabled() && !content_.sold;
    app::Rect b = bounds();
    b.x += shake_ > 0.0f ? 8.0f * std::sin(shake_ * 34.0f) * shake_ : 0.0f;
    b.y += (1.0f - shown) * 50.0f - 6.0f * lift_;
    const Vector2 center{b.x + b.width / 2.0f, b.y + b.height / 2.0f};
    if (lift_ > 0.02f) {
        decor::glow(center, b.width * 0.75f, decor::alpha(content_.accent, 0.20f * lift_));
    }

    if (content_.card != nullptr) {
        CardWidget face(*content_.card, app::Rect{b.x, b.y, b.width, b.height - kTagHeight - 10.0f});
        face.setHighlighted(hovered_ && active);
        face.draw(res);
        drawPriceTag(res, app::Rect{b.x + 18.0f, b.y + b.height - kTagHeight, b.width - 36.0f, kTagHeight});
        if (content_.sold) {
            DrawRectangleRounded(draw::rl(app::Rect{b.x, b.y, b.width, b.height - kTagHeight - 10.0f}), 0.1f, 8,
                                 Color{6, 6, 10, 170});
        }
    } else {
        decor::framedPanel(b, active && hovered_ ? theme::gold : decor::mix(content_.accent, Color{60, 60, 80, 255}, 0.45f));
        const Vector2 medal{b.x + 44.0f, b.y + 48.0f};
        DrawCircleV(medal, 30.0f, Color{10, 10, 18, 255});
        DrawCircleV(medal, 27.0f, decor::mix(content_.accent, Color{20, 20, 30, 255}, 0.74f));
        const Texture2D* picture = content_.artName.empty() ? nullptr : res.art(content_.artName);
        if (picture != nullptr) {
            draw::picture(*picture, medal, 58.0f);
        }
        DrawRing(medal, 27.0f, 30.0f, 0.0f, 360.0f, 32, content_.accent);
        if (picture == nullptr) {
            decor::iconNamed(res, content_.iconName, content_.icon, medal, 16.0f, decor::mix(content_.accent, WHITE, 0.55f));
        }
        draw::text(res, FontRole::Small, content_.kind, Vector2{b.x + 84.0f, b.y + 16.0f}, theme::textDim);
        draw::wrapped(res, FontRole::Body, content_.name, app::Rect{b.x + 84.0f, b.y + 36.0f, b.width - 94.0f, 50.0f},
                      theme::text, false);
        draw::wrapped(res, FontRole::Small, content_.description,
                      app::Rect{b.x + 16.0f, b.y + 84.0f, b.width - 32.0f, b.height - 130.0f}, theme::textDim, false);
        drawPriceTag(res, app::Rect{b.x + b.width - 116.0f, b.y + b.height - kTagHeight - 12.0f, 100.0f, kTagHeight});
        if (content_.sold) {
            DrawRectangleRounded(draw::rl(b), 0.1f, 8, Color{6, 6, 10, 170});
        }
    }
    if (content_.sold) {
        decor::stamp(res, content_.soldLabel, Vector2{center.x, center.y - (content_.card != nullptr ? 20.0f : 0.0f)}, -14.0f,
                     theme::bad);
    }
}

}  // namespace game::ui
