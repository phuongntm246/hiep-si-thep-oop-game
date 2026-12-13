#include "game/app/BattleLayout.h"

#include <algorithm>

namespace game::app {

namespace {
constexpr float kHandOverlapStep = 0.93f;   // share of a card's width between neighbours when there is room
constexpr float kArcDropPerStep = 2.0f;     // outer cards hang lower: drop = (steps from the middle)^2 * this
constexpr float kArcMaxDrop = 18.0f;
constexpr float kHandTop = kScreenHeight - BattleLayout::kCardHeight - kArcMaxDrop;  // lowest card touches the edge
constexpr float kFanDegreesPerCard = 3.4f;
constexpr float kFanMaxSpread = 26.0f;
constexpr float kHandMaxWidth = 860.0f;  // between the pile counters
constexpr float kEnemyWidth = 180.0f;
constexpr float kEnemyHeight = 220.0f;
constexpr float kEnemyAreaLeft = 560.0f;
constexpr float kEnemyAreaWidth = 680.0f;
constexpr float kEnemyTop = 150.0f;
constexpr float kSlotSize = 48.0f;
constexpr float kFooterHeight = 118.0f;
}  // namespace

Rect BattleLayout::handCard(std::size_t index, std::size_t handSize) const {
    if (handSize == 0) handSize = 1;
    float step = kCardWidth * kHandOverlapStep;
    if (handSize > 1) step = std::min(step, (kHandMaxWidth - kCardWidth) / static_cast<float>(handSize - 1));
    const float total = step * static_cast<float>(handSize - 1) + kCardWidth;
    const float left = (kScreenWidth - total) / 2.0f;
    const float fromCenter = static_cast<float>(index) - static_cast<float>(handSize - 1) / 2.0f;
    const float drop = std::min(fromCenter * fromCenter * kArcDropPerStep, kArcMaxDrop);  // outer cards sit lower
    return {left + step * static_cast<float>(index), kHandTop + drop, kCardWidth, kCardHeight};
}

float BattleLayout::handCardAngle(std::size_t index, std::size_t handSize) const {
    if (handSize <= 1) return 0.0f;
    const float fromCenter = static_cast<float>(index) - static_cast<float>(handSize - 1) / 2.0f;
    return fromCenter * std::min(kFanDegreesPerCard, kFanMaxSpread / static_cast<float>(handSize));
}

Rect BattleLayout::enemy(std::size_t index, std::size_t count) const {
    if (count == 0) count = 1;
    const float slot = kEnemyAreaWidth / static_cast<float>(count);
    const float x = kEnemyAreaLeft + slot * static_cast<float>(index) + (slot - kEnemyWidth) / 2.0f;
    return {x, kEnemyTop, kEnemyWidth, kEnemyHeight};
}

Rect BattleLayout::player() const { return {140.0f, kEnemyTop, 200.0f, kEnemyHeight}; }

Rect BattleLayout::combatantFooter(const Rect& figure) const {
    return {figure.x, figure.y + figure.height, figure.width, kFooterHeight};
}

Rect BattleLayout::potionSlot(std::size_t slot) const {
    return {20.0f + (kSlotSize + 8.0f) * static_cast<float>(slot), 60.0f, kSlotSize, kSlotSize};
}

Rect BattleLayout::endTurnButton() const { return {kScreenWidth - 206.0f, 492.0f, 186.0f, 54.0f}; }

Rect BattleLayout::drawPile() const { return {22.0f, kScreenHeight - 92.0f, 72.0f, 72.0f}; }

Rect BattleLayout::discardPile() const { return {kScreenWidth - 94.0f, kScreenHeight - 92.0f, 72.0f, 72.0f}; }

Rect BattleLayout::exhaustPile() const { return {kScreenWidth - 80.0f, kScreenHeight - 150.0f, 44.0f, 44.0f}; }

Vec2 BattleLayout::energyOrb() const { return {72.0f, kScreenHeight - 160.0f}; }

float BattleLayout::playLineY() const { return kHandTop - 40.0f; }

}  // namespace game::app
