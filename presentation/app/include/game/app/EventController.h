#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "game/app/ActiveRun.h"
#include "game/app/AppServices.h"
#include "game/app/SceneNavigator.h"
#include "game/app/StageFlow.h"
#include "game/core/run/TreasureEvent.h"

namespace game::app {

// UC08 treasure event: wraps core::TreasureEvent (relic or gold), then "Tiếp tục".
class EventController final {
public:
    EventController(AppServices& services, ActiveRun& run, SceneNavigator& nav);

    const std::string& title() const;  // node title
    std::vector<std::string> optionLabels() const;
    std::vector<std::string> optionDescriptions() const;
    bool choose(std::size_t index);  // false if already decided or out of range
    bool decided() const noexcept { return event_.isDone(); }
    std::optional<std::size_t> chosenIndex() const noexcept { return event_.chosenIndex(); }
    void continueToMap();  // only after a choice -> StageFlow::completeStage
    void openPause();

private:
    ActiveRun& run_;
    SceneNavigator& nav_;
    StageFlow flow_;
    core::TreasureEvent event_;
};

}  // namespace game::app
