#pragma once

#include "game/core/IBattleState.h"

namespace game::core {

class IBattleStateHost;

// State: battle won; runs OnBattleWon relics, clears battle-only state; rejects requests.
class VictoryState final : public IBattleState {
public:
    explicit VictoryState(IBattleStateHost& host) noexcept : host_(host) {}
    BattlePhase phase() const override { return BattlePhase::Victory; }
    void enter() override;
    CommandResult handlePlayCard(const PlayCardCommand& cmd) override;
    CommandResult handleUsePotion(const UsePotionCommand& cmd) override;
    CommandResult endTurn() override;

private:
    IBattleStateHost& host_;  // association: the engine that owns this state
};

}  // namespace game::core
