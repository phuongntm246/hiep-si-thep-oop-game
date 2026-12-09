#include "game/core/run/ScoreCalculator.h"

#include <utility>

namespace game::core {

RunSummary::RunSummary(int floorsCleared, int enemiesKilled, int elitesKilled, bool bossDefeated, bool won, int score,
                       std::vector<std::string> deckTitles)
    : floorsCleared_(floorsCleared),
      enemiesKilled_(enemiesKilled),
      elitesKilled_(elitesKilled),
      bossDefeated_(bossDefeated),
      won_(won),
      score_(score),
      deckTitles_(std::move(deckTitles)) {}

ScoreCalculator::ScoreCalculator(ScoreRules rules) : rules_(rules) {}

RunSummary ScoreCalculator::summarize(const RunSession& session) const {
    const RunStats& stats = session.stats();
    const int floors = session.floorsCleared();
    const int score = rules_.perFloor() * floors + rules_.perEnemy() * stats.enemiesKilled() +
                      rules_.perElite() * stats.elitesKilled() + (stats.bossDefeated() ? rules_.bossBonus() : 0);
    std::vector<std::string> titles;
    const Player& player = session.player();
    titles.reserve(player.deckSize());
    for (std::size_t i = 0; i < player.deckSize(); ++i) titles.push_back(player.cardAt(i).title());
    return RunSummary(floors, stats.enemiesKilled(), stats.elitesKilled(), stats.bossDefeated(),
                      session.status() == RunStatus::Won, score, std::move(titles));
}

}  // namespace game::core
