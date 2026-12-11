#pragma once

#include <optional>
#include <string>
#include <vector>

#include "game/app/ActiveRun.h"
#include "game/app/SceneNavigator.h"
#include "game/core/run/NodeType.h"
#include "game/core/run/RunSession.h"

namespace game::app {

// UC02: the 10-node map. Node states come from the run (StageNode::stateFor / RunSession::canEnter).
class MapController final {
public:
    struct NodeView {
        int stageIndex;
        core::NodeType type;
        core::NodeState state;  // Completed / Available (current) / Locked
        std::string title;      // node title from stages.json
        std::string typeLabel;  // Vietnamese node kind
    };

    MapController(ActiveRun& run, SceneNavigator& nav) noexcept : run_(run), nav_(nav) {}

    std::vector<NodeView> nodes() const;
    core::EnterResult select(int stageIndex);  // Ok -> opens the node's scene; otherwise nothing happens
    const core::RunSession& session() const { return run_.session(); }
    std::optional<std::string> takeSaveFailure() noexcept { return run_.takeSaveFailure(); }  // failed auto-save
    void openPause();
    void openDeck();

private:
    ActiveRun& run_;
    SceneNavigator& nav_;
};

}  // namespace game::app
