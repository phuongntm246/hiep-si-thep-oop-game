#pragma once

#include <memory>
#include <optional>
#include <string>

#include "game/core/IRandom.h"
#include "game/core/run/RunSession.h"
#include "game/infra/run/RunFactory.h"

namespace game::app {

// Holder of the run being played, or none (main menu). Composition: owns the RunBundle (nodes + session).
// Also carries the auto-save failure notice: it belongs to the run's persistence, outlives a scene change and
// must survive end() so the main menu can still show why the last save/erase failed.
class ActiveRun final {
public:
    bool has() const noexcept { return bundle_.has_value(); }
    core::RunSession& session();              // throws std::logic_error if there is no run
    const core::RunSession& session() const;  // throws std::logic_error if there is no run
    void start(infra::RunBundle bundle);
    // The one place that decides which random stream a stage uses (seeded by stageSeed(current stage)).
    // Callers get the core::IRandom abstraction (DIP), so battle/reward/event/shop never name core::Random.
    std::unique_ptr<core::IRandom> stageRandom() const;  // throws std::logic_error if there is no run
    void end() noexcept { bundle_.reset(); }

    void reportSaveFailure(std::string message) { saveFailure_ = std::move(message); }
    std::optional<std::string> takeSaveFailure() noexcept;  // the pending notice, once

private:
    std::optional<infra::RunBundle> bundle_;
    std::optional<std::string> saveFailure_;
};

}  // namespace game::app
