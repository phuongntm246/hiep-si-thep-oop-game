#pragma once

#include <cstddef>

#include "game/app/Geometry.h"

namespace game::app {

// Pure geometry of the battle screen (1280x720). Shared by input hit-testing and drawing, so both agree.
class BattleLayout final {
public:
    Rect handCard(std::size_t index, std::size_t handSize) const;  // fits up to 10 cards (overlapping)
    Rect enemy(std::size_t index, std::size_t count) const;
    Rect player() const;
    Rect potionSlot(std::size_t slot) const;
    Rect endTurnButton() const;
    Rect drawPile() const;
    Rect discardPile() const;
    float playLineY() const;  // non-targeted cards are played when dropped above this line

    static constexpr float kCardWidth = 120.0f;
    static constexpr float kCardHeight = 170.0f;
};

}  // namespace game::app
