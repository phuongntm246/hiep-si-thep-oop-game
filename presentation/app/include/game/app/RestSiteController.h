#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "game/app/ActiveRun.h"
#include "game/app/AppServices.h"
#include "game/app/SceneNavigator.h"
#include "game/app/StageFlow.h"
#include "game/core/run/RestSiteVisit.h"

namespace game::app {

// UC07: wraps core::RestSiteVisit (the rules live there); one action, then "Tiếp tục".
class RestSiteController final {
public:
    enum class Step { Choosing, Smithing, Done };

    RestSiteController(AppServices& services, ActiveRun& run, SceneNavigator& nav);

    Step step() const noexcept { return step_; }
    int healAmount() const { return visit_.healAmount(); }
    bool canSmith() const { return visit_.canSmith(); }
    core::RestResult rest();
    void beginSmith();  // only if canSmith()
    void cancelSmith() noexcept;
    std::vector<std::size_t> upgradableIndices() const { return visit_.upgradableIndices(); }
    core::RestResult smith(std::size_t masterDeckIndex);
    const std::string& message() const noexcept { return message_; }
    const core::RunSession& session() const { return run_.session(); }
    void continueToMap();  // only after the action -> StageFlow::completeStage
    void openPause();

private:
    void report(core::RestResult result);

    ActiveRun& run_;
    SceneNavigator& nav_;
    StageFlow flow_;
    core::RestSiteVisit visit_;
    Step step_ = Step::Choosing;
    std::string message_;
};

}  // namespace game::app
