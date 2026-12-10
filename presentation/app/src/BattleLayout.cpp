#include "game/app/BattleLayout.h"

namespace game::app {

namespace {
constexpr float kHandTop = kScreenHeight - BattleLayout::kCardHeight - 20.0f;
constexpr float kHandMaxWidth = 860.0f;  // between the pile counters
constexpr float kEnemyWidth = 180.0f;
constexpr float kEnemyHeight = 220.0f;
constexpr float kEnemyAreaLeft = 560.0f;
constexpr float kEnemyAreaWidth = 680.0f;
constexpr float kEnemyTop = 150.0f;
constexpr float kSlotSize = 48.0f;
}  // namespace

Rect BattleLayout::handCard(std::size_t index, std::size_t handSize) const {
    if (handSize == 0) handSize = 1;
    const float gap = 10.0f;
    float step = kCardWidth + gap;
    const float natural = step * static_cast<float>(handSize) - gap;
    if (natural > kHandMaxWidth) step = (kHandMaxWidth - kCardWidth) / static_cast<float>(handSize - 1);
    const float total = step * static_cast<float>(handSize - 1) + kCardWidth;
    const float left = (kScreenWidth - total) / 2.0f;
    return {left + step * static_cast<float>(index), kHandTop, kCardWidth, kCardHeight};
}

Rect BattleLayout::enemy(std::size_t index, std::size_t count) const {
    if (count == 0) count = 1;
    const float slot = kEnemyAreaWidth / static_cast<float>(count);
    const float x = kEnemyAreaLeft + slot * static_cast<float>(index) + (slot - kEnemyWidth) / 2.0f;
    return {x, kEnemyTop, kEnemyWidth, kEnemyHeight};
}

Rect BattleLayout::player() const { return {140.0f, kEnemyTop, 200.0f, kEnemyHeight}; }

Rect BattleLayout::potionSlot(std::size_t slot) const {
    return {20.0f + (kSlotSize + 8.0f) * static_cast<float>(slot), 60.0f, kSlotSize, kSlotSize};
}

Rect BattleLayout::endTurnButton() const { return {kScreenWidth - 200.0f, kHandTop - 70.0f, 180.0f, 50.0f}; }

Rect BattleLayout::drawPile() const { return {20.0f, kScreenHeight - 90.0f, 70.0f, 70.0f}; }

Rect BattleLayout::discardPile() const { return {kScreenWidth - 90.0f, kScreenHeight - 90.0f, 70.0f, 70.0f}; }

float BattleLayout::playLineY() const { return kHandTop - 40.0f; }

}  // namespace game::app
