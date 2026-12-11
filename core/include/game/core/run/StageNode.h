#pragma once

#include <string>
#include <vector>

#include "game/core/run/NodeType.h"

namespace game::core {

// One node of the 10-stage map (spec §5.2 #15). Encapsulation: the completed flag only moves forward.
class StageNode final {
public:
    StageNode(int stageIndex, NodeType type, std::string title, std::vector<std::string> enemyIds);  // index >= 1

    int stageIndex() const noexcept { return stageIndex_; }
    NodeType nodeType() const noexcept { return type_; }
    const std::string& title() const noexcept { return title_; }
    const std::vector<std::string>& enemyIds() const noexcept { return enemyIds_; }
    bool isCompleted() const noexcept { return completed_; }
    bool isCombat() const noexcept { return core::isCombat(type_); }
    NodeState stateFor(int currentStage) const noexcept;  // Completed if done; Available if current; else Locked

private:
    // Only RunSession may complete a node, so "every node before the current one is completed, none after" holds
    // even though the nodes are held non-const elsewhere.
    friend class RunSession;
    void markCompleted() noexcept { completed_ = true; }  // idempotent

    int stageIndex_;
    NodeType type_;
    std::string title_;
    std::vector<std::string> enemyIds_;
    bool completed_ = false;
};

}  // namespace game::core
