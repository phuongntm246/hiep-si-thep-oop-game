#pragma once

#include <cstddef>
#include <optional>

#include "game/core/IBattleState.h"

namespace game::core {

class Combatant;
class IBattleStateHost;

// State: the only phase that accepts cards, potions and End Turn.
class PlayerTurnState final : public IBattleState {
public:
    explicit PlayerTurnState(IBattleStateHost& host) noexcept : host_(host) {}
    BattlePhase phase() const override { return BattlePhase::PlayerTurn; }
    void enter() override;
    CommandResult handlePlayCard(const PlayCardCommand& cmd) override;
    CommandResult handleUsePotion(const UsePotionCommand& cmd) override;
    CommandResult endTurn() override;

private:
    bool resolveTarget(Targeting targeting, const std::optional<std::size_t>& enemyIndex, Combatant*& out);

    IBattleStateHost& host_;  // association: the engine that owns this state
};

}  // namespace game::core
