#pragma once

#include <cstddef>
#include <memory>
#include <optional>
#include <vector>

#include "game/app/ActiveRun.h"
#include "game/app/AppServices.h"
#include "game/app/SceneNavigator.h"
#include "game/app/StageFlow.h"
#include "game/core/Card.h"
#include "game/core/run/ItemDefinitions.h"
#include "game/core/run/RewardService.h"
#include "game/core/run/ScoreCalculator.h"

namespace game::app {

// Result screen (UC06): reward panel after a won battle, or the run summary after defeat / the boss.
class RewardController final {
public:
    enum class Mode { Reward, Summary };

    RewardController(AppServices& services, ActiveRun& run, SceneNavigator& nav);

    Mode mode() const noexcept { return reward_ ? Mode::Reward : Mode::Summary; }

    // ---- Reward mode (precondition: mode() == Reward) ----
    const core::CombatReward& reward() const;
    const std::vector<std::unique_ptr<core::Card>>& cardChoices() const noexcept { return choices_; }  // previews
    const core::RelicDefinition* relic() const;  // Elite reward (name + description); nullptr when none
    void chooseCard(std::size_t index);            // out of range: ignored
    void skipCard();  // "Bỏ qua thẻ thưởng" (UC06 alt): no card, gold/relic still claimed, stage completed
    std::optional<std::size_t> chosen() const noexcept { return chosen_; }
    void confirm();                                // claim (chosen card, if any) -> StageFlow::completeStage

    // ---- Summary mode ----
    const core::RunSummary& summary() const;  // precondition: mode() == Summary
    void backToMenu();

private:
    AppServices& services_;
    ActiveRun& run_;
    StageFlow flow_;
    std::optional<core::CombatReward> reward_;
    std::vector<std::unique_ptr<core::Card>> choices_;
    std::optional<std::size_t> chosen_;
    std::optional<core::RunSummary> summary_;
};

}  // namespace game::app
