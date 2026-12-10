#include "game/app/EventController.h"

#include "game/core/Random.h"

namespace game::app {

namespace {
core::TreasureEvent makeEvent(const AppServices& services, const core::RunSession& session) {
    core::Random rng(session.stageSeed(session.currentStage()));
    return services.game.treasures().generate(session, rng);
}
}  // namespace

EventController::EventController(AppServices& services, ActiveRun& run, SceneNavigator& nav)
    : run_(run), nav_(nav), flow_(run, services.saves, nav), event_(makeEvent(services, run.session())) {}

const std::string& EventController::title() const { return run_.session().currentNode().title(); }

std::vector<std::string> EventController::optionLabels() const {
    std::vector<std::string> labels;
    for (const auto& option : event_.options()) labels.push_back(option->label());
    return labels;
}

std::vector<std::string> EventController::optionDescriptions() const {
    std::vector<std::string> descriptions;
    for (const auto& option : event_.options()) descriptions.push_back(option->description());
    return descriptions;
}

bool EventController::choose(std::size_t index) { return event_.choose(run_.session(), index); }

void EventController::continueToMap() {
    if (event_.isDone()) flow_.completeStage();
}

void EventController::openPause() { nav_.push(SceneId::Pause); }

}  // namespace game::app
