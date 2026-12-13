#pragma once

#include <cstddef>

#include "game/app/Geometry.h"

namespace game::app {

// Pure geometry of the battle screen (1280x720). Shared by input hit-testing and drawing, so both agree.
class BattleLayout final {
public:
    // Resting place of a hand card: a fanned arc that fits up to 10 cards (overlapping). The rectangle is the
    // unrotated card, which is what hit-testing uses; handCardAngle is the tilt the view adds.
    Rect handCard(std::size_t index, std::size_t handSize) const;
    float handCardAngle(std::size_t index, std::size_t handSize) const;  // degrees, negative = leaning left
    Rect enemy(std::size_t index, std::size_t count) const;
    Rect player() const;
    // Strip below a figure reserved for its HP bar, name, status badges and phase label; no other clickable
    // HUD part may reach into it.
    Rect combatantFooter(const Rect& figure) const;
    Rect potionSlot(std::size_t slot) const;
    Rect endTurnButton() const;
    Rect drawPile() const;
    Rect discardPile() const;
    Rect exhaustPile() const;
    Vec2 energyOrb() const;  // centre of the energy counter
    float playLineY() const;  // non-targeted cards are played when dropped above this line

    static constexpr float kCardWidth = 136.0f;
    static constexpr float kCardHeight = 190.0f;
};

}  // namespace game::app
