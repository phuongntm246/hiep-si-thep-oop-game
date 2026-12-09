#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

#include "game/core/Player.h"
#include "game/core/run/NodeType.h"
#include "game/core/run/RunSnapshot.h"
#include "game/core/run/StageNode.h"

namespace game::core {

enum class RunStatus { InProgress, Won, Lost };
enum class EnterResult { Ok, Locked, AlreadyCompleted, RunOver };

// State of one climb from stage 1 to the last stage (spec §5.2 #16).
// Composition: owns the Player (who owns HP, gold, master deck, relics, potions: the single source of truth).
// Aggregation: borrows the StageNodes (owned by infra::RunBundle, which destroys this session first).
// Map rule (UC02): stages before currentStage are completed, currentStage is the only enterable node.
class RunSession final {
public:
    // stages: index order 1..N, non-null; 1 <= currentStage <= N; nodes before currentStage get completed.
    RunSession(std::unique_ptr<Player> player, std::vector<StageNode*> stages, std::uint32_t seed, int currentStage,
               RunStats stats);
    RunSession(const RunSession&) = delete;
    RunSession& operator=(const RunSession&) = delete;

    // ---- map (UC02) ----
    int currentStage() const noexcept { return currentStage_; }
    int stageCount() const noexcept { return static_cast<int>(stages_.size()); }
    const StageNode& node(int stageIndex) const;  // 1-based; throws std::out_of_range
    const StageNode& currentNode() const { return node(currentStage_); }
    std::vector<const StageNode*> stages() const;  // map view in index order
    EnterResult canEnter(int stageIndex) const;
    bool isFinished() const noexcept { return status_ != RunStatus::InProgress; }
    // Marks the current node done and moves on; completing the last node wins the run.
    // Throws std::logic_error if the run is over, or if a combat node has no recorded victory.
    void completeCurrentStage();
    int floorsCleared() const;  // number of completed nodes

    // ---- player (delegation) ----
    Player& player() noexcept { return *player_; }
    const Player& player() const noexcept { return *player_; }
    int currentHp() const noexcept { return player_->currentHp(); }
    int maxHp() const noexcept { return player_->maxHp(); }
    int gold() const noexcept { return player_->gold(); }

    // ---- master deck ----
    bool upgradeCard(std::size_t deckIndex);  // false if out of range or not upgradable
    bool hasUpgradableCard() const;
    std::vector<std::size_t> upgradableIndices() const;

    // ---- battle outcome / stats ----
    // Victory on the current combat node; Elite kills also count as elite kills, Boss marks the boss defeated.
    // Throws std::logic_error if the run is over, the node is not a combat node or the victory is already recorded.
    void recordVictory(int enemiesKilled);
    void recordDefeat(int enemiesKilled);  // status -> Lost; same preconditions as recordVictory
    bool victoryRecorded() const noexcept { return victoryRecorded_; }
    const RunStats& stats() const noexcept { return stats_; }
    RunStatus status() const noexcept { return status_; }

    // ---- determinism ----
    std::uint32_t seed() const noexcept { return seed_; }
    std::uint32_t stageSeed(int stageIndex) const noexcept;  // stable per (seed, stage)

    RunSnapshot toSnapshot() const;  // throws std::logic_error once the run is over (nothing to save)

private:
    void requireCombatInProgress(const char* what) const;

    std::unique_ptr<Player> player_;  // composition
    std::vector<StageNode*> stages_;  // aggregation
    std::uint32_t seed_;
    int currentStage_;
    RunStats stats_;
    RunStatus status_ = RunStatus::InProgress;
    bool victoryRecorded_ = false;
};

}  // namespace game::core
