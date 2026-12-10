#pragma once

#include "widgets/Widget.h"

namespace game::core {
class Card;
}

namespace game::ui {

// Draws one card face (cost, title, type, description). Non-owning view of a core::Card: the card's data and
// playability come from core (the battle passes engine.canPlay(i) as `playable`), never from a UI rule.
class CardWidget final : public Widget {
public:
    CardWidget(const core::Card& card, const app::Rect& bounds, bool playable = true) noexcept
        : Widget(bounds), card_(&card), playable_(playable) {}

    void draw(const ResourceCache& res) const override;
    bool handle(const app::InputSnapshot& input) override;  // tracks hover; true on click inside

    void setHighlighted(bool highlighted) noexcept { highlighted_ = highlighted; }
    bool hovered() const noexcept { return hovered_; }

private:
    const core::Card* card_;  // association: owned by the player's master deck or a reward preview
    bool playable_;
    bool highlighted_ = false;
    bool hovered_ = false;
};

}  // namespace game::ui
