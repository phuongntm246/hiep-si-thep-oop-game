#include "game/app/MapController.h"

#include "game/app/SceneRouting.h"
#include "game/app/UiText.h"

namespace game::app {

std::vector<MapController::NodeView> MapController::nodes() const {
    const core::RunSession& session = run_.session();
    std::vector<NodeView> views;
    for (const core::StageNode* node : session.stages()) {
        views.push_back({node->stageIndex(), node->nodeType(), node->stateFor(session.currentStage()), node->title(),
                         text::of(node->nodeType())});
    }
    return views;
}

core::EnterResult MapController::select(int stageIndex) {
    const core::RunSession& session = run_.session();
    const core::EnterResult result = session.canEnter(stageIndex);
    if (result == core::EnterResult::Ok) nav_.replace(sceneForNode(session.node(stageIndex).nodeType()));
    return result;
}

void MapController::openPause() { nav_.push(SceneId::Pause); }

void MapController::openDeck() { nav_.push(SceneId::DeckView); }

}  // namespace game::app
