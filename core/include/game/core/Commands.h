#pragma once

#include <cstddef>
#include <optional>

#include "game/core/IBattleCommand.h"

namespace game::core {

// UC03: play the card at handIndex, optionally on an enemy (index into the engine's enemy list).
class PlayCardCommand final : public IBattleCommand {
public:
    explicit PlayCardCommand(std::size_t handIndex, std::optional<std::size_t> targetEnemy = std::nullopt) noexcept
        : handIndex_(handIndex), targetEnemy_(targetEnemy) {}
    std::size_t handIndex() const noexcept { return handIndex_; }
    const std::optional<std::size_t>& targetEnemy() const noexcept { return targetEnemy_; }
    CommandResult execute(IBattleState& state) const override { return state.handlePlayCard(*this); }

private:
    std::size_t handIndex_;
    std::optional<std::size_t> targetEnemy_;
};

// UC04: drink the potion in a slot, optionally on an enemy.
class UsePotionCommand final : public IBattleCommand {
public:
    explicit UsePotionCommand(std::size_t slot, std::optional<std::size_t> targetEnemy = std::nullopt) noexcept
        : slot_(slot), targetEnemy_(targetEnemy) {}
    std::size_t slot() const noexcept { return slot_; }
    const std::optional<std::size_t>& targetEnemy() const noexcept { return targetEnemy_; }
    CommandResult execute(IBattleState& state) const override { return state.handleUsePotion(*this); }

private:
    std::size_t slot_;
    std::optional<std::size_t> targetEnemy_;
};

// UC05: end the player's turn.
class EndTurnCommand final : public IBattleCommand {
public:
    CommandResult execute(IBattleState& state) const override { return state.endTurn(); }
};

}  // namespace game::core
