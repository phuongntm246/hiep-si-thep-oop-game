#include "game/core/run/RestSiteVisit.h"

#include <algorithm>
#include <stdexcept>

namespace game::core {

RestSiteVisit::RestSiteVisit(RunSession& session, int healPercent) : session_(session), healPercent_(healPercent) {
    if (session_.isFinished() || session_.currentNode().nodeType() != NodeType::RestSite)
        throw std::logic_error("RestSiteVisit: current node is not a Rest Site");
    if (healPercent_ < 0 || healPercent_ > 100) throw std::invalid_argument("RestSiteVisit: healPercent outside 0..100");
}

int RestSiteVisit::healAmount() const {
    const int maxHp = session_.maxHp();
    return std::min(maxHp * healPercent_ / 100, maxHp - session_.currentHp());
}

RestResult RestSiteVisit::rest() {
    if (acted_) return RestResult::AlreadyActed;
    session_.player().heal(healAmount());
    acted_ = true;
    return RestResult::Ok;
}

bool RestSiteVisit::canSmith() const { return !acted_ && session_.hasUpgradableCard(); }

std::vector<std::size_t> RestSiteVisit::upgradableIndices() const { return session_.upgradableIndices(); }

RestResult RestSiteVisit::smith(std::size_t deckIndex) {
    if (acted_) return RestResult::AlreadyActed;
    if (!session_.hasUpgradableCard()) return RestResult::NothingToUpgrade;
    if (!session_.upgradeCard(deckIndex)) return RestResult::InvalidIndex;
    acted_ = true;
    return RestResult::Ok;
}

}  // namespace game::core
