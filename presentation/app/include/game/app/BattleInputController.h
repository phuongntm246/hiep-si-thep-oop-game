#pragma once

#include <cstddef>
#include <optional>

#include "game/app/BattleLayout.h"
#include "game/app/Geometry.h"
#include "game/app/InputSnapshot.h"
#include "game/core/CombatEngine.h"

namespace game::app {

// UC03/04/05: turns pointer/keyboard input into battle commands. Owns the drag state machine; every rule
// (energy, targets, phase) is decided by the engine, which answers with a CommandResult.
//   Idle --press on hand card--> DraggingCard --release--> play (enemy rect / above play line) or cancel
//   Idle --digit 1..9--> CardSelected --click enemy (targeted) / click above play line or Enter (untargeted)-->
//   play; any other click drops the selection and acts as in Idle; ESC/right click cancels
//   Idle --click potion slot--> TargetingPotion (targeted potion) --click enemy--> use; ESC/right click cancels
class BattleInputController final {
public:
    enum class Mode { Idle, DraggingCard, CardSelected, TargetingPotion };

    BattleInputController(core::CombatEngine& engine, const BattleLayout& layout) noexcept
        : engine_(engine), layout_(layout) {}

    void handle(const InputSnapshot& input, bool locked);  // locked = HUD animating or not the player's turn
    bool cancel();  // drops a drag/selection/targeting; false if there was nothing to cancel (ESC -> Pause)

    Mode mode() const noexcept { return mode_; }
    std::optional<std::size_t> activeCard() const noexcept { return card_; }  // dragged or keyboard-selected
    std::optional<std::size_t> targetingPotion() const noexcept { return potion_; }
    Vec2 dragPos() const noexcept { return dragPos_; }
    std::optional<std::size_t> hoveredEnemy() const noexcept { return hoveredEnemy_; }
    std::optional<core::CommandResult> lastRejection() const noexcept { return lastRejection_; }
    void clearRejection() noexcept { lastRejection_.reset(); }

private:
    std::optional<std::size_t> handCardAt(Vec2 p) const;
    std::optional<std::size_t> livingEnemyAt(Vec2 p) const;
    std::optional<std::size_t> potionSlotAt(Vec2 p) const;
    void playCard(std::size_t handIndex, std::optional<std::size_t> target);
    void usePotion(std::size_t slot, std::optional<std::size_t> target);
    void run(const core::IBattleCommand& command);
    void handleIdle(const InputSnapshot& input);
    void handleDrag(const InputSnapshot& input);
    void handleSelected(const InputSnapshot& input);
    void handlePotion(const InputSnapshot& input);
    void reset() noexcept;

    core::CombatEngine& engine_;  // association
    const BattleLayout& layout_;
    Mode mode_ = Mode::Idle;
    std::optional<std::size_t> card_;
    std::optional<std::size_t> potion_;
    Vec2 dragPos_;
    std::optional<std::size_t> hoveredEnemy_;
    std::optional<core::CommandResult> lastRejection_;
};

}  // namespace game::app
