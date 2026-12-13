#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace game::core {

// Saved form of one master-deck card (spec "MasterDeckIds" + the upgrade flag).
class DeckEntry final {
public:
    DeckEntry(std::string cardId, bool upgraded);  // id non-empty
    const std::string& cardId() const noexcept { return cardId_; }
    bool upgraded() const noexcept { return upgraded_; }

private:
    std::string cardId_;
    bool upgraded_;
};

// Run statistics for the summary (F1.3.2). Invariants: counts >= 0, elitesKilled <= enemiesKilled.
class RunStats final {
public:
    RunStats() noexcept = default;
    RunStats(int enemiesKilled, int elitesKilled, bool bossDefeated);

    int enemiesKilled() const noexcept { return enemiesKilled_; }
    int elitesKilled() const noexcept { return elitesKilled_; }
    bool bossDefeated() const noexcept { return bossDefeated_; }

    void addKills(int enemies, bool elite);  // enemies >= 0
    void markBossDefeated() noexcept { bossDefeated_ = true; }

private:
    int enemiesKilled_ = 0;
    int elitesKilled_ = 0;
    bool bossDefeated_ = false;
};

// Plain picture of a run between stages: what save.json stores and RunFactory restores.
// Self-consistency is checked here; ids against the catalog are checked by infrastructure.
// Invariants: currentStage >= 1; 1 <= currentHp <= maxHp; gold >= 0; deck non-empty.
class RunSnapshot final {
public:
    RunSnapshot(std::uint32_t seed, int currentStage, int currentHp, int maxHp, int gold, std::vector<DeckEntry> deck,
                std::vector<std::string> relicIds, std::vector<std::string> potionIds, RunStats stats);

    std::uint32_t seed() const noexcept { return seed_; }
    int currentStage() const noexcept { return currentStage_; }
    int currentHp() const noexcept { return currentHp_; }
    int maxHp() const noexcept { return maxHp_; }
    int gold() const noexcept { return gold_; }
    const std::vector<DeckEntry>& deck() const noexcept { return deck_; }
    const std::vector<std::string>& relicIds() const noexcept { return relicIds_; }
    // By potion slot: "" is an empty slot before a held potion; empty slots after the last potion are not listed.
    const std::vector<std::string>& potionIds() const noexcept { return potionIds_; }
    const RunStats& stats() const noexcept { return stats_; }

private:
    std::uint32_t seed_;
    int currentStage_;
    int currentHp_;
    int maxHp_;
    int gold_;
    std::vector<DeckEntry> deck_;
    std::vector<std::string> relicIds_;
    std::vector<std::string> potionIds_;
    RunStats stats_;
};

}  // namespace game::core
