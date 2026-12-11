#include "game/app/BattleInputController.h"

#include "game/core/Card.h"
#include "game/core/Commands.h"
#include "game/core/Enemy.h"
#include "game/core/Player.h"
#include "game/core/Potion.h"

namespace game::app {

void BattleInputController::handle(const InputSnapshot& input, bool locked) {
    dragPos_ = input.mouse;
    hoveredEnemy_ = livingEnemyAt(input.mouse);
    if (locked) {
        reset();
        return;
    }
    if (mode_ != Mode::Idle && (input.rightPressed || input.escPressed)) {
        reset();
        return;
    }
    switch (mode_) {
        case Mode::Idle: handleIdle(input); return;
        case Mode::DraggingCard: handleDrag(input); return;
        case Mode::CardSelected: handleSelected(input); return;
        case Mode::TargetingPotion: handlePotion(input); return;
    }
}

bool BattleInputController::cancel() {
    if (mode_ == Mode::Idle) return false;
    reset();
    return true;
}

void BattleInputController::reset() noexcept {
    mode_ = Mode::Idle;
    card_.reset();
    potion_.reset();
}

void BattleInputController::handleIdle(const InputSnapshot& input) {
    if (input.endTurnKey || (input.leftPressed && layout_.endTurnButton().contains(input.mouse))) {
        run(core::EndTurnCommand{});
        return;
    }
    if (input.digitPressed >= 1) {
        const auto index = static_cast<std::size_t>(input.digitPressed - 1);
        if (index < engine_.deck().size(core::Pile::Hand)) {
            card_ = index;
            mode_ = Mode::CardSelected;
        }
        return;
    }
    if (!input.leftPressed) return;
    if (const auto card = handCardAt(input.mouse)) {
        card_ = card;
        mode_ = Mode::DraggingCard;
        return;
    }
    if (const auto slot = potionSlotAt(input.mouse)) {
        const core::Potion* potion = engine_.player().potionAt(*slot);
        if (potion == nullptr) return;  // empty slot: nothing to do
        if (potion->targeting() == core::Targeting::SingleEnemy) {
            potion_ = slot;
            mode_ = Mode::TargetingPotion;
        } else {
            usePotion(*slot, std::nullopt);
        }
    }
}

void BattleInputController::handleDrag(const InputSnapshot& input) {
    if (!input.leftReleased) return;
    const std::size_t index = *card_;
    reset();
    const core::Card& card = engine_.deck().cardAt(core::Pile::Hand, index);
    if (card.requiresTarget()) {
        if (const auto target = livingEnemyAt(input.mouse)) playCard(index, target);
    } else if (input.mouse.y < layout_.playLineY()) {
        playCard(index, std::nullopt);
    }
}

void BattleInputController::handleSelected(const InputSnapshot& input) {
    if (input.digitPressed >= 1) {
        const auto index = static_cast<std::size_t>(input.digitPressed - 1);
        if (index < engine_.deck().size(core::Pile::Hand)) card_ = index;
        return;
    }
    const std::size_t index = *card_;
    const bool needsTarget = engine_.deck().cardAt(core::Pile::Hand, index).requiresTarget();
    if (input.leftPressed && needsTarget) {
        const auto target = livingEnemyAt(input.mouse);
        if (!target) return;  // keep the selection until a valid click
        reset();
        playCard(index, target);
    } else if (input.leftPressed) {
        reset();
        // Same play zone as a drag release; any other click (End Turn, a hand card, a potion) does its own job.
        if (input.mouse.y < layout_.playLineY() && !layout_.endTurnButton().contains(input.mouse) &&
            !potionSlotAt(input.mouse)) {
            playCard(index, std::nullopt);
        } else {
            handleIdle(input);
        }
    } else if (input.enterPressed && !needsTarget) {
        reset();
        playCard(index, std::nullopt);
    }
}

void BattleInputController::handlePotion(const InputSnapshot& input) {
    if (!input.leftPressed) return;
    const auto target = livingEnemyAt(input.mouse);
    if (!target) return;
    const std::size_t slot = *potion_;
    reset();
    usePotion(slot, target);
}

void BattleInputController::playCard(std::size_t handIndex, std::optional<std::size_t> target) {
    run(core::PlayCardCommand(handIndex, target));
}

void BattleInputController::usePotion(std::size_t slot, std::optional<std::size_t> target) {
    run(core::UsePotionCommand(slot, target));
}

void BattleInputController::run(const core::IBattleCommand& command) {
    const core::CommandResult result = engine_.execute(command);
    if (result == core::CommandResult::Ok) lastRejection_.reset();
    else lastRejection_ = result;
}

std::optional<std::size_t> BattleInputController::handCardAt(Vec2 p) const {
    const std::size_t count = engine_.deck().size(core::Pile::Hand);
    for (std::size_t i = count; i-- > 0;) {  // topmost (rightmost, drawn last) first
        if (layout_.handCard(i, count).contains(p)) return i;
    }
    return std::nullopt;
}

std::optional<std::size_t> BattleInputController::livingEnemyAt(Vec2 p) const {
    const std::size_t count = engine_.enemyCount();
    for (std::size_t i = 0; i < count; ++i) {
        if (engine_.enemy(i).isAlive() && layout_.enemy(i, count).contains(p)) return i;
    }
    return std::nullopt;
}

std::optional<std::size_t> BattleInputController::potionSlotAt(Vec2 p) const {
    const auto slots = static_cast<std::size_t>(engine_.player().potionSlots());
    for (std::size_t i = 0; i < slots; ++i) {
        if (layout_.potionSlot(i).contains(p)) return i;
    }
    return std::nullopt;
}

}  // namespace game::app
