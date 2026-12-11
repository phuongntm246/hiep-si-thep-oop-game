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
    if (bundle_) {
        *bundle_ = std::move(bundle);  // RunBundle's move-assignment drops the old session before its nodes
    } else {
        bundle_.emplace(std::move(bundle));
    }
}

std::optional<std::string> ActiveRun::takeSaveFailure() noexcept {
    std::optional<std::string> notice = std::move(saveFailure_);
    saveFailure_.reset();
    return notice;
}

}  // namespace game::app
