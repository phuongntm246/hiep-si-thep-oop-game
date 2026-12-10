#include "game/app/ActiveRun.h"

#include <stdexcept>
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

void ActiveRun::start(infra::RunBundle bundle) {
    bundle_.reset();  // the old session goes before the new bundle arrives
    bundle_.emplace(std::move(bundle));
}

}  // namespace game::app
