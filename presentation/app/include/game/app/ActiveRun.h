#pragma once

#include <optional>

#include "game/core/run/RunSession.h"
#include "game/infra/run/RunFactory.h"

namespace game::app {

// Holder of the run being played, or none (main menu). Composition: owns the RunBundle (nodes + session).
class ActiveRun final {
public:
    bool has() const noexcept { return bundle_.has_value(); }
    core::RunSession& session();              // throws std::logic_error if there is no run
    const core::RunSession& session() const;  // throws std::logic_error if there is no run
    void start(infra::RunBundle bundle);
    void end() noexcept { bundle_.reset(); }

private:
    std::optional<infra::RunBundle> bundle_;
};

}  // namespace game::app
