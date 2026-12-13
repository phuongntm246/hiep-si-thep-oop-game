#pragma once

#include "widgets/Widget.h"

#include <raylib.h>

namespace game::core {
class Card;
}

namespace game::ui {

// Draws one card face: rarity-coloured trim, type-coloured banner, art window, cost orb and a description with
// highlighted numbers/keywords. Non-owning view of a core::Card: the card's data and playability come from
// core (the battle passes engine.canPlay(i) as `playable`), never from a UI rule.
class CardWidget final : public Widget {
public:
    CardWidget(const core::Card& card, const app::Rect& bounds, bool playable = true) noexcept
        : Widget(bounds), card_(&card), playable_(playable) {}

    void draw(const ResourceCache& res) const override;  // fills bounds()
    // The same face centred on `center`, rotated and scaled (hand fan, drag tilt, fly-out); scale 1 = bounds().
    void drawAt(const ResourceCache& res, Vector2 center, float rotationDeg, float scale, float alpha = 1.0f) const;
    bool handle(const app::InputSnapshot& input) override;  // tracks hover; true on click inside

    void setHighlighted(bool highlighted) noexcept { highlighted_ = highlighted; }
    // Soft halo around the card (e.g. "playable now"); alpha 0 = none.
    void setGlow(Color glow) noexcept { glow_ = glow; }
    bool hovered() const noexcept { return hovered_; }

private:
    void drawFace(const ResourceCache& res, float zoom, float alpha) const;  // local 150x210 space, centred

    const core::Card* card_;  // association: owned by the player's master deck or a reward preview
    bool playable_;
    bool highlighted_ = false;
    bool hovered_ = false;
    Color glow_{0, 0, 0, 0};
};

}  // namespace game::ui
