#include "game/core/run/RewardService.h"

#include <stdexcept>
#include <utility>

#include "../Require.h"
#include "ContentPicker.h"

namespace game::core {

CombatReward::CombatReward(int stageIndex, int gold, std::vector<std::string> cardChoices,
                           std::optional<std::string> relicId)
    : stageIndex_(detail::requirePositive(stageIndex, "CombatReward stageIndex")),
      gold_(detail::requireNonNegative(gold, "CombatReward gold")),
      cardChoices_(std::move(cardChoices)),
      relicId_(std::move(relicId)) {}

RewardService::RewardService(const IContentCatalog& catalog, const ICardFactory& cards, const IRelicFactory& relics)
    : catalog_(catalog), cards_(cards), relics_(relics) {}

CombatReward RewardService::generate(const RunSession& session, IRandom& rng) const {
    if (!session.victoryRecorded()) throw std::logic_error("RewardService::generate: no recorded victory");
    const StageNode& node = session.currentNode();
    const RewardRule& rule = catalog_.config().reward(node.nodeType());

    const int gold = rng.nextInt(rule.gold().min(), rule.gold().max());
    std::vector<std::string> cards =
        detail::pickCards(catalog_, rule.cardCount(), rule.guaranteedRare(), rule.weights(), rng);
    std::optional<std::string> relic;
    if (rule.relic()) {
        std::vector<const RelicDefinition*> pool;  // only the configured tiers: starter relics stay treasure-only
        for (const RelicDefinition* candidate : detail::unownedRelics(catalog_, session.player()))
            if (rule.dropsRelicTier(candidate->tier())) pool.push_back(candidate);
        if (!pool.empty()) relic = detail::takeRandom(pool, rng)->id();
    }
    return CombatReward(node.stageIndex(), gold, std::move(cards), std::move(relic));
}

void RewardService::claim(RunSession& session, CombatReward& reward, std::optional<std::size_t> chosenCard) const {
    if (reward.isClaimed()) throw std::logic_error("RewardService::claim: reward already claimed");
    if (reward.stageIndex() != session.currentStage() || !session.victoryRecorded())
        throw std::logic_error("RewardService::claim: reward does not belong to the current won stage");
    if (chosenCard && *chosenCard >= reward.cardChoices().size())
        throw std::out_of_range("RewardService::claim: card choice out of range");

    // Build everything first so a factory failure leaves the run unchanged.
    std::unique_ptr<Card> card = chosenCard ? cards_.createCard(reward.cardChoices()[*chosenCard], false) : nullptr;
    std::unique_ptr<Relic> relic = reward.relicId() ? relics_.createRelic(*reward.relicId()) : nullptr;

    Player& player = session.player();
    player.addGold(reward.gold());
    if (card) player.addCard(std::move(card));
    if (relic) player.addRelic(std::move(relic));
    reward.claimed_ = true;
}

}  // namespace game::core
