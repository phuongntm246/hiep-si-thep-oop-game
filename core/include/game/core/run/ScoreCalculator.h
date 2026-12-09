#pragma once

#include <string>
#include <vector>

#include "game/core/run/GameConfig.h"
#include "game/core/run/RunSession.h"

namespace game::core {

// End-of-run summary (F1.3.2, UC06 defeat panel).
class RunSummary final {
public:
    RunSummary(int floorsCleared, int enemiesKilled, int elitesKilled, bool bossDefeated, bool won, int score,
               std::vector<std::string> deckTitles);

    int floorsCleared() const noexcept { return floorsCleared_; }
    int enemiesKilled() const noexcept { return enemiesKilled_; }
    int elitesKilled() const noexcept { return elitesKilled_; }
    bool bossDefeated() const noexcept { return bossDefeated_; }
    bool won() const noexcept { return won_; }
    int score() const noexcept { return score_; }
    const std::vector<std::string>& deckTitles() const noexcept { return deckTitles_; }

private:
    int floorsCleared_;
    int enemiesKilled_;
    int elitesKilled_;
    bool bossDefeated_;
    bool won_;
    int score_;
    std::vector<std::string> deckTitles_;
};

// score = perFloor*floors + perEnemy*kills + perElite*eliteKills + (boss ? bossBonus : 0); weights from config.
class ScoreCalculator final {
public:
    explicit ScoreCalculator(ScoreRules rules);
    RunSummary summarize(const RunSession& session) const;

private:
    ScoreRules rules_;
};

}  // namespace game::core
