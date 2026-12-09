#pragma once

#include <cstddef>
#include <vector>

#include "game/core/run/RunSession.h"

namespace game::core {

enum class RestResult { Ok, AlreadyActed, NothingToUpgrade, InvalidIndex };

// One visit to a Rest Site (UC07): exactly one action, either Rest (heal) or Smith (upgrade one card).
// Association: borrows the session for the visit's lifetime.
class RestSiteVisit final {
public:
    // Throws std::logic_error unless the current node is a RestSite of a running run;
    // std::invalid_argument unless 0 <= healPercent <= 100.
    RestSiteVisit(RunSession& session, int healPercent);

    int healAmount() const;  // min(floor(maxHp * healPercent / 100), maxHp - currentHp)
    RestResult rest();
    bool canSmith() const;   // not acted yet and some card can be upgraded
    std::vector<std::size_t> upgradableIndices() const;
    RestResult smith(std::size_t deckIndex);  // AlreadyActed > NothingToUpgrade > InvalidIndex
    bool isDone() const noexcept { return acted_; }

private:
    RunSession& session_;
    int healPercent_;
    bool acted_ = false;
};

}  // namespace game::core
