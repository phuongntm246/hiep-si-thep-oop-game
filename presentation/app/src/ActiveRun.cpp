#include "game/app/ActiveRun.h"

#include <stdexcept>

#include "game/core/Random.h"
#include <utility>

namespace game::app {

core::RunSession& ActiveRun::session() {
    if (!bundle_) throw std::logic_error("ActiveRun: no run in progress");
    return bundle_->session();
}

const core::RunSession& ActiveRun::session() const {
    if (!bundle_) throw std::logic_error("ActiveRun: no run in progress");
    return bundle_->session();
}

std::unique_ptr<core::IRandom> ActiveRun::stageRandom() const {
    const core::RunSession& run = session();
    return std::make_unique<core::Random>(run.stageSeed(run.currentStage()));
}

void ActiveRun::start(infra::RunBundle bundle) {
    bundle_.reset();  // the old session goes before the new bundle arrives
    bundle_.emplace(std::move(bundle));
}

std::optional<std::string> ActiveRun::takeSaveFailure() noexcept {
    std::optional<std::string> notice = std::move(saveFailure_);
    saveFailure_.reset();
    return notice;
}

}  // namespace game::app
