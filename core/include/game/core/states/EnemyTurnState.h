#pragma once

#include "game/core/IBattleState.h"

namespace game::core {

class IBattleStateHost;

// State: enemies act in order; every player request is rejected with NotPlayerTurn.
class EnemyTurnState final : public IBattleState {
public:
    explicit EnemyTurnState(IBattleStateHost& host) noexcept : host_(host) {}
    BattlePhase phase() const override { return BattlePhase::EnemyTurn; }
    void enter() override;
    CommandResult handlePlayCard(const PlayCardCommand& cmd) override;
    CommandResult handleUsePotion(const UsePotionCommand& cmd) override;
    CommandResult endTurn() override;

private:
    IBattleStateHost& host_;  // association: the engine that owns this state
};

}  // namespace game::core
