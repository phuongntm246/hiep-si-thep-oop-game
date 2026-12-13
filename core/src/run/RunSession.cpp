#include "game/core/run/RunSession.h"

#include <stdexcept>
#include <string>
#include <utility>

#include "../Require.h"

namespace game::core {

// ---- StageNode ----

StageNode::StageNode(int stageIndex, NodeType type, std::string title, std::vector<std::string> enemyIds)
    : stageIndex_(detail::requirePositive(stageIndex, "StageNode index")),
      type_(type),
      title_(std::move(title)),
      enemyIds_(std::move(enemyIds)) {}

NodeState StageNode::stateFor(int currentStage) const noexcept {
    if (completed_) return NodeState::Completed;
    return stageIndex_ == currentStage ? NodeState::Available : NodeState::Locked;
}

// ---- snapshot value types ----

DeckEntry::DeckEntry(std::string cardId, bool upgraded) : cardId_(std::move(cardId)), upgraded_(upgraded) {
    if (cardId_.empty()) throw std::invalid_argument("DeckEntry card id must not be empty");
}

RunStats::RunStats(int enemiesKilled, int elitesKilled, bool bossDefeated)
    : enemiesKilled_(detail::requireNonNegative(enemiesKilled, "RunStats enemiesKilled")),
      elitesKilled_(detail::requireNonNegative(elitesKilled, "RunStats elitesKilled")),
      bossDefeated_(bossDefeated) {
    if (elitesKilled_ > enemiesKilled_) throw std::invalid_argument("RunStats elitesKilled must be <= enemiesKilled");
}

void RunStats::addKills(int enemies, bool elite) {
    detail::requireNonNegative(enemies, "RunStats::addKills enemies");
    enemiesKilled_ += enemies;
    if (elite) elitesKilled_ += enemies;
}

RunSnapshot::RunSnapshot(std::uint32_t seed, int currentStage, int currentHp, int maxHp, int gold,
                         std::vector<DeckEntry> deck, std::vector<std::string> relicIds,
                         std::vector<std::string> potionIds, RunStats stats)
    : seed_(seed),
      currentStage_(detail::requirePositive(currentStage, "RunSnapshot currentStage")),
      currentHp_(detail::requirePositive(currentHp, "RunSnapshot currentHp")),
      maxHp_(detail::requirePositive(maxHp, "RunSnapshot maxHp")),
      gold_(detail::requireNonNegative(gold, "RunSnapshot gold")),
      deck_(std::move(deck)),
      relicIds_(std::move(relicIds)),
      potionIds_(std::move(potionIds)),
      stats_(stats) {
    if (currentHp_ > maxHp_) throw std::invalid_argument("RunSnapshot currentHp must be <= maxHp");
    if (deck_.empty()) throw std::invalid_argument("RunSnapshot deck must not be empty");
}

// ---- RunSession ----

RunSession::RunSession(std::unique_ptr<Player> player, std::vector<StageNode*> stages, std::uint32_t seed,
                       int currentStage, RunStats stats)
    : player_(std::move(player)), stages_(std::move(stages)), seed_(seed), currentStage_(currentStage), stats_(stats) {
    if (!player_) throw std::invalid_argument("RunSession: null player");
    if (stages_.empty()) throw std::invalid_argument("RunSession: no stages");
    for (std::size_t i = 0; i < stages_.size(); ++i) {
        if (!stages_[i]) throw std::invalid_argument("RunSession: null stage");
        if (stages_[i]->stageIndex() != static_cast<int>(i) + 1)
            throw std::invalid_argument("RunSession: stages must be in index order 1..N");
    }
    if (currentStage_ < 1 || currentStage_ > stageCount())
        throw std::out_of_range("RunSession: currentStage outside 1..stageCount");
    for (StageNode* node : stages_)
        if (node->stageIndex() < currentStage_) node->markCompleted();
}

const StageNode& RunSession::node(int stageIndex) const {
    if (stageIndex < 1 || stageIndex > stageCount()) throw std::out_of_range("RunSession::node: no such stage");
    return *stages_[static_cast<std::size_t>(stageIndex - 1)];
}

std::vector<const StageNode*> RunSession::stages() const { return {stages_.begin(), stages_.end()}; }

EnterResult RunSession::canEnter(int stageIndex) const {
    if (isFinished()) return EnterResult::RunOver;
    if (stageIndex < 1 || stageIndex > stageCount()) return EnterResult::Locked;
    if (node(stageIndex).isCompleted()) return EnterResult::AlreadyCompleted;
    return stageIndex == currentStage_ ? EnterResult::Ok : EnterResult::Locked;
}

void RunSession::completeCurrentStage() {
    if (isFinished()) throw std::logic_error("RunSession::completeCurrentStage: the run is over");
    StageNode& current = *stages_[static_cast<std::size_t>(currentStage_ - 1)];
    if (current.isCombat() && !victoryRecorded_)
        throw std::logic_error("RunSession::completeCurrentStage: combat node without a recorded victory");
    current.markCompleted();
    victoryRecorded_ = false;
    if (currentStage_ == stageCount())
        status_ = RunStatus::Won;
    else
        ++currentStage_;
}

int RunSession::floorsCleared() const {
    int count = 0;
    for (const StageNode* node : stages_)
        if (node->isCompleted()) ++count;
    return count;
}

bool RunSession::upgradeCard(std::size_t deckIndex) {
    if (deckIndex >= player_->deckSize()) return false;
    return player_->cardAt(deckIndex).upgrade();
}

bool RunSession::hasUpgradableCard() const {
    for (std::size_t i = 0; i < player_->deckSize(); ++i)
        if (player_->cardAt(i).canUpgrade()) return true;
    return false;
}

std::vector<std::size_t> RunSession::upgradableIndices() const {
    std::vector<std::size_t> indices;
    for (std::size_t i = 0; i < player_->deckSize(); ++i)
        if (player_->cardAt(i).canUpgrade()) indices.push_back(i);
    return indices;
}

void RunSession::requireCombatInProgress(const char* what) const {
    if (isFinished()) throw std::logic_error(std::string(what) + ": the run is over");
    if (!currentNode().isCombat()) throw std::logic_error(std::string(what) + ": current node is not a combat node");
    if (victoryRecorded_) throw std::logic_error(std::string(what) + ": victory already recorded");
}

void RunSession::recordVictory(int enemiesKilled) {
    requireCombatInProgress("RunSession::recordVictory");
    const NodeType type = currentNode().nodeType();
    stats_.addKills(enemiesKilled, type == NodeType::EliteCombat);
    if (type == NodeType::Boss) stats_.markBossDefeated();
    victoryRecorded_ = true;
}

void RunSession::recordDefeat(int enemiesKilled) {
    requireCombatInProgress("RunSession::recordDefeat");
    stats_.addKills(enemiesKilled, currentNode().nodeType() == NodeType::EliteCombat);
    status_ = RunStatus::Lost;
}

std::uint32_t RunSession::stageSeed(int stageIndex) const noexcept {
    return seed_ ^ (static_cast<std::uint32_t>(stageIndex) * 0x9E3779B9u);  // golden-ratio spread
}

RunSnapshot RunSession::toSnapshot() const {
    if (isFinished()) throw std::logic_error("RunSession::toSnapshot: the run is over");
    std::vector<DeckEntry> deck;
    deck.reserve(player_->deckSize());
    for (std::size_t i = 0; i < player_->deckSize(); ++i) {
        const Card& card = player_->cardAt(i);
        deck.emplace_back(card.id(), card.isUpgraded());
    }
    std::vector<std::string> relics;
    for (std::size_t i = 0; i < player_->relicCount(); ++i) relics.push_back(player_->relicAt(i).id());
    std::vector<std::string> potions;  // one entry per slot so a restored belt has the same gaps
    for (std::size_t slot = 0; slot < static_cast<std::size_t>(player_->potionSlots()); ++slot) {
        const Potion* potion = player_->potionAt(slot);
        potions.push_back(potion ? potion->id() : std::string());
    }
    while (!potions.empty() && potions.back().empty()) potions.pop_back();
    return RunSnapshot(seed_, currentStage_, currentHp(), maxHp(), gold(), std::move(deck), std::move(relics),
                       std::move(potions), stats_);
}

}  // namespace game::core
