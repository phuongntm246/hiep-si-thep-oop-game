#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "game/core/IRandom.h"
#include "game/core/run/IContentCatalog.h"
#include "game/core/run/IItemFactories.h"
#include "game/core/run/RunSession.h"

namespace game::core {

// The loot of one won combat node (UC06): gold, up to N card ids to pick one from, an optional relic.
class CombatReward final {
public:
    CombatReward(int stageIndex, int gold, std::vector<std::string> cardChoices, std::optional<std::string> relicId);

    int stageIndex() const noexcept { return stageIndex_; }
    int gold() const noexcept { return gold_; }
    const std::vector<std::string>& cardChoices() const noexcept { return cardChoices_; }
    const std::optional<std::string>& relicId() const noexcept { return relicId_; }
    bool isClaimed() const noexcept { return claimed_; }

private:
    friend class RewardService;  // only the service may mark it claimed
    int stageIndex_;
    int gold_;
    std::vector<std::string> cardChoices_;
    std::optional<std::string> relicId_;
    bool claimed_ = false;
};

// SRP: combat reward rules only (generation from config + granting). Depends on abstractions (DIP).
class RewardService final {
public:
    RewardService(const IContentCatalog& catalog, const ICardFactory& cards, const IRelicFactory& relics);

    // Reward for the current node; requires a recorded victory on a combat node (std::logic_error otherwise).
    // Gold in the node's range; distinct non-basic cards (first guaranteedRare are rare, the rest rolled
    // by rarity weight); a relic the player does not own if the rule says so and one is left.
    CombatReward generate(const RunSession& session, IRandom& rng) const;

    // Grants gold, the chosen card (nullopt = "Bỏ qua thẻ thưởng") and the relic. Does not complete the stage.
    // Throws std::out_of_range for a bad card index, std::logic_error if already claimed or for another stage.
    void claim(RunSession& session, CombatReward& reward, std::optional<std::size_t> chosenCard) const;

private:
    const IContentCatalog& catalog_;
    const ICardFactory& cards_;
    const IRelicFactory& relics_;
};

}  // namespace game::core
