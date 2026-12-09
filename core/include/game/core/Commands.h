#pragma once

#include <cstddef>
#include <optional>

namespace game::core {

// Request object for UC03: the UI builds it and hands it to CombatEngine, which routes it to the current state.
class PlayCardCommand final {
public:
    explicit PlayCardCommand(std::size_t handIndex, std::optional<std::size_t> targetEnemy = std::nullopt) noexcept
        : handIndex_(handIndex), targetEnemy_(targetEnemy) {}
    std::size_t handIndex() const noexcept { return handIndex_; }
    const std::optional<std::size_t>& targetEnemy() const noexcept { return targetEnemy_; }

private:
    std::size_t handIndex_;
    std::optional<std::size_t> targetEnemy_;  // index into the engine's enemy list
};

// Request object for UC04.
class UsePotionCommand final {
public:
    explicit UsePotionCommand(std::size_t slot, std::optional<std::size_t> targetEnemy = std::nullopt) noexcept
        : slot_(slot), targetEnemy_(targetEnemy) {}
    std::size_t slot() const noexcept { return slot_; }
    const std::optional<std::size_t>& targetEnemy() const noexcept { return targetEnemy_; }

private:
    std::size_t slot_;
    std::optional<std::size_t> targetEnemy_;
};

}  // namespace game::core
