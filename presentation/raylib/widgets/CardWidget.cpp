#include "widgets/CardWidget.h"

#include "Draw.h"

#include <game/app/UiText.h>
#include <game/core/Card.h>

#include <rlgl.h>

#include <algorithm>
#include <string>

namespace game::ui {

namespace {

// The face is designed once in this local size and scaled to whatever bounds the card gets.
constexpr float kFaceWidth = 150.0f;
constexpr float kFaceHeight = 210.0f;
constexpr float kCorner = 11.0f;

Color faded(Color c, float alpha) { return Fade(c, alpha * static_cast<float>(c.a) / 255.0f); }

}  // namespace

bool CardWidget::handle(const app::InputSnapshot& input) {
    hovered_ = bounds().contains(input.mouse);
    return enabled() && hovered_ && input.leftPressed;
}

void CardWidget::draw(const ResourceCache& res) const {
    const app::Vec2 c = bounds().center();
    drawAt(res, Vector2{c.x, c.y}, 0.0f, 1.0f);
}

void CardWidget::drawAt(const ResourceCache& res, Vector2 center, float rotationDeg, float scale, float alpha) const {
    const float zoom = scale * bounds().width / kFaceWidth;
    rlPushMatrix();
    rlTranslatef(center.x, center.y, 0.0f);
    rlRotatef(rotationDeg, 0.0f, 0.0f, 1.0f);
    rlScalef(zoom, zoom * (bounds().height / bounds().width) * (kFaceWidth / kFaceHeight), 1.0f);
    drawFace(res, zoom, alpha);
    rlPopMatrix();
}

void CardWidget::drawFace(const ResourceCache& res, float zoom, float alpha) const {
    const float x0 = -kFaceWidth / 2.0f;
    const float y0 = -kFaceHeight / 2.0f;
    const app::Rect card{x0, y0, kFaceWidth, kFaceHeight};
    const Color type = theme::cardType(card_->type());
    const Color trim = theme::rarity(card_->rarity());

    draw::softShadow(card, kCorner, 9.0f, 0.5f * alpha);
    if (glow_.a > 0) {
        draw::glow(card, kCorner, faded(glow_, alpha), 9.0f);
    }
    // Layered frame: ink edge, rarity trim, dark body.
    DrawRectangleRounded(draw::rl(card), 2.0f * kCorner / kFaceWidth, 8, faded(theme::ink, alpha));
    draw::gradientRounded(app::Rect{x0 + 1.5f, y0 + 1.5f, kFaceWidth - 3.0f, kFaceHeight - 3.0f}, kCorner - 1.5f,
                          faded(theme::lighten(trim, 0.15f), alpha), faded(theme::darken(trim, 0.5f), alpha));
    draw::gradientRounded(app::Rect{x0 + 4.5f, y0 + 4.5f, kFaceWidth - 9.0f, kFaceHeight - 9.0f}, kCorner - 4.0f,
                          faded(Color{50, 46, 66, 255}, alpha), faded(Color{22, 20, 32, 255}, alpha));

    // Type-coloured title banner.
    const app::Rect banner{x0 + 8.0f, y0 + 8.0f, kFaceWidth - 16.0f, 26.0f};
    draw::gradientRounded(banner, 6.0f, faded(theme::lighten(type, 0.18f), alpha), faded(theme::darken(type, 0.3f), alpha));
    DrawRectangleRec(Rectangle{banner.x + 6.0f, banner.y + 1.5f, banner.width - 12.0f, 1.0f}, faded(theme::highlight, alpha));
    const std::string title = card_->title();
    const float titleRoom = banner.width - 30.0f;
    float titleSize = 14.5f;
    const float titleWidth = draw::measureSized(res, true, titleSize, zoom, title).x;
    if (titleWidth > titleRoom) {
        titleSize *= titleRoom / titleWidth;  // long names shrink instead of spilling over the frame
    }
    draw::textSized(res, true, titleSize, zoom, title, Vector2{banner.x + 26.0f + titleRoom / 2.0f, banner.y + 13.0f},
                    faded(card_->isUpgraded() ? theme::upgraded : theme::text, alpha), true);

    // Art window: the card's icon on a type-tinted gradient.
    const app::Rect art{x0 + 10.0f, y0 + 38.0f, kFaceWidth - 20.0f, 72.0f};
    draw::gradientRounded(art, 5.0f, faded(theme::darken(type, 0.45f), alpha), faded(theme::darken(type, 0.82f), alpha));
    draw::radialGlow(Vector2{0.0f, art.y + art.height / 2.0f}, 42.0f, faded(theme::lighten(type, 0.3f), 0.4f * alpha));
    draw::iconShaded(res, icons::card(res, card_->id()), Vector2{0.0f, art.y + art.height / 2.0f - 2.0f}, 58.0f,
                     theme::lighten(type, 0.85f), theme::lighten(type, 0.45f), 0.0f, alpha);
    draw::roundedOutline(art, 5.0f, 1.5f, faded(theme::darken(trim, 0.25f), alpha));

    // Type label riding the art window's lower edge, with the rarity gem.
    const std::string typeName = app::text::of(card_->type());
    const float labelWidth = draw::measureSized(res, false, 10.5f, zoom, typeName).x + 18.0f;
    const app::Rect label{-labelWidth / 2.0f, art.y + art.height - 8.0f, labelWidth, 16.0f};
    DrawRectangleRounded(draw::rl(label), 1.0f, 6, faded(theme::darken(trim, 0.3f), alpha));
    DrawRectangleRounded(Rectangle{label.x + 1.0f, label.y + 1.0f, label.width - 2.0f, label.height - 2.0f}, 1.0f, 6,
                         faded(Color{30, 28, 42, 255}, alpha));
    draw::textSized(res, false, 10.5f, zoom, typeName, Vector2{0.0f, label.y + 8.0f}, faded(theme::lighten(trim, 0.2f), alpha));
    const Vector2 gem{0.0f, y0 + kFaceHeight - 10.0f};
    DrawPoly(gem, 4, 6.0f, 0.0f, faded(theme::ink, alpha));
    DrawPoly(gem, 4, 4.2f, 0.0f, faded(trim, alpha));
    DrawPoly(Vector2{gem.x - 0.8f, gem.y - 0.8f}, 4, 1.6f, 0.0f, faded(theme::lighten(trim, 0.6f), alpha));

    // Description, vertically centred; upgraded cards show their numbers in green.
    const app::Rect textBox{x0 + 11.0f, y0 + 122.0f, kFaceWidth - 22.0f, 72.0f};
    // Long descriptions step down in size until they fit the box.
    float textSize = 13.5f;
    float used = draw::richTextHeightSized(res, textSize, zoom, card_->description(), textBox.width);
    while (used > textBox.height && textSize > 10.0f) {
        textSize -= 1.0f;
        used = draw::richTextHeightSized(res, textSize, zoom, card_->description(), textBox.width);
    }
    draw::richTextSized(res, textSize, zoom, card_->description(),
                        app::Rect{textBox.x, textBox.y + std::max(0.0f, (textBox.height - used) / 2.0f), textBox.width,
                                  textBox.height},
                        faded(theme::text, alpha), true, faded(card_->isUpgraded() ? theme::upgraded : theme::number, alpha));

    // Glossy cost orb.
    const Vector2 orb{x0 + 17.0f, y0 + 17.0f};
    const Color orbColor = playable_ ? theme::energy : Color{120, 116, 130, 255};
    DrawCircleV(Vector2{orb.x + 1.0f, orb.y + 2.0f}, 17.0f, faded(BLACK, 0.5f * alpha));
    DrawCircleV(orb, 16.5f, faded(theme::ink, alpha));
    DrawCircleV(orb, 14.8f, faded(theme::lighten(orbColor, 0.35f), alpha));
    DrawCircleGradient(Vector2{orb.x, orb.y - 3.0f}, 13.2f, faded(theme::lighten(orbColor, 0.12f), alpha),
                       faded(theme::darken(orbColor, 0.38f), alpha));
    DrawEllipse(static_cast<int>(orb.x - 3.0f), static_cast<int>(orb.y - 7.0f), 6.5f, 3.2f, faded(WHITE, 0.4f * alpha));
    draw::textSized(res, true, 19.0f, zoom, std::to_string(card_->cost()), Vector2{orb.x, orb.y + 0.5f},
                    faded(playable_ ? theme::ink : Color{90, 20, 20, 255}, alpha));

    if (!playable_) {
        DrawRectangleRounded(draw::rl(card), 2.0f * kCorner / kFaceWidth, 8, faded(Color{6, 6, 12, 255}, 0.42f * alpha));
    }
    if (highlighted_) {
        draw::glow(card, kCorner, faded(theme::gold, alpha), 7.0f);
    } else if (hovered_) {
        draw::roundedOutline(card, kCorner, 1.5f, faded(theme::text, 0.8f * alpha));
    }
}

}  // namespace game::ui
