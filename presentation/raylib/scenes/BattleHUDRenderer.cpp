#include "scenes/BattleHUDRenderer.h"

#include "Draw.h"
#include "widgets/Button.h"
#include "widgets/CardWidget.h"

#include <game/app/UiText.h>
#include <game/core/Card.h>
#include <game/core/CombatEngine.h>
#include <game/core/DeckManager.h>
#include <game/core/Enemy.h>
#include <game/core/Intent.h>
#include <game/core/Player.h>
#include <game/core/Potion.h>
#include <game/core/Relic.h>

#include <algorithm>
#include <cmath>
#include <string>

namespace game::ui {

namespace {

using Kind = app::VisualEventQueue::Kind;

Color statusColor(core::StatusType type) {
    switch (type) {
        case core::StatusType::Strength:
            return Color{220, 120, 60, 255};
        case core::StatusType::Weak:
            return Color{140, 160, 90, 255};
        case core::StatusType::Vulnerable:
            return Color{200, 80, 160, 255};
    }
    return theme::accent;
}

Color enemyColor(const std::string& id) {
    unsigned hash = 2166136261u;
    for (const char c : id) {
        hash = (hash ^ static_cast<unsigned char>(c)) * 16777619u;
    }
    return Color{static_cast<unsigned char>(90 + hash % 120), static_cast<unsigned char>(60 + (hash >> 8) % 110),
                 static_cast<unsigned char>(70 + (hash >> 16) % 120), 255};
}

void drawShield(Vector2 c, float s, Color color) {
    DrawRectangleRounded(Rectangle{c.x - s, c.y - s, 2 * s, 1.2f * s}, 0.3f, 6, color);
    DrawTriangle(Vector2{c.x - s, c.y + 0.2f * s}, Vector2{c.x, c.y + 1.2f * s}, Vector2{c.x + s, c.y + 0.2f * s}, color);
}

void drawSword(Vector2 c, float s, Color color) {
    DrawLineEx(Vector2{c.x - s, c.y + s}, Vector2{c.x + s, c.y - s}, 4.0f, color);
    DrawLineEx(Vector2{c.x - s * 0.9f, c.y + s * 0.2f}, Vector2{c.x - s * 0.2f, c.y + s * 0.9f}, 4.0f, color);
}

void drawArrow(Vector2 c, float s, bool up, Color color) {
    const float d = up ? -1.0f : 1.0f;
    DrawLineEx(Vector2{c.x, c.y - d * s}, Vector2{c.x, c.y + d * s}, 5.0f, color);
    if (up) {
        DrawTriangle(Vector2{c.x, c.y - s - 6}, Vector2{c.x - 9, c.y - s + 6}, Vector2{c.x + 9, c.y - s + 6}, color);
    } else {
        DrawTriangle(Vector2{c.x, c.y + s + 6}, Vector2{c.x + 9, c.y + s - 6}, Vector2{c.x - 9, c.y + s - 6}, color);
    }
}

std::string pileLabel(const char* name, std::size_t count) { return std::string(name) + ": " + std::to_string(count); }

}  // namespace

void BattleHUDRenderer::update(float dtSeconds) {
    time_ += dtSeconds;
    const app::VisualEventQueue& queue = battle_.hudView().queue();
    if (queue.startedCount() == seenStarted_) {
        return;
    }
    seenStarted_ = queue.startedCount();
    const app::VisualEventQueue::VisualEvent* event = queue.current();
    if (event == nullptr) {
        return;
    }
    switch (event->kind) {
        case Kind::Damage:
        case Kind::EnemyDefeated:
            res_.play(Sfx::Hit);
            break;
        case Kind::Block:
            res_.play(Sfx::Block);
            break;
        case Kind::CardPlayed:
        case Kind::PotionUsed:
        case Kind::DeckReshuffled:
            res_.play(Sfx::Card);
            break;
        case Kind::BattleEnded:
            res_.play(battle_.hudView().ended() == core::BattleOutcome::Victory ? Sfx::Victory : Sfx::Defeat);
            break;
        case Kind::Heal:
        case Kind::Status:
        case Kind::TurnStarted:
        case Kind::BossPhase:
            break;
    }
}

Vector2 BattleHUDRenderer::anchorFor(core::Side side, std::size_t enemyIndex) const {
    const app::BattleLayout& layout = battle_.layout();
    const app::Rect r = side == core::Side::Player ? layout.player()
                                                   : layout.enemy(enemyIndex, battle_.engine().enemyCount());
    return Vector2{r.x + r.width / 2.0f, r.y + r.height * 0.35f};
}

Vector2 BattleHUDRenderer::shakeFor(core::Side side, std::size_t enemyIndex) const {
    const app::VisualEventQueue& queue = battle_.hudView().queue();
    const auto* event = queue.current();
    if (event == nullptr || event->kind != Kind::Damage || event->side != side ||
        (side == core::Side::Enemy && event->enemyIndex != enemyIndex)) {
        return Vector2{0, 0};
    }
    const float strength = 10.0f * (1.0f - queue.progress());
    return Vector2{strength * std::sin(queue.progress() * 40.0f), 0.0f};
}

void BattleHUDRenderer::draw() const {
    drawBackground();
    drawTopBar();
    drawPotions();
    drawPlayer();
    drawEnemies();
    drawPilesAndEnergy();
    drawEndTurn();
    drawDragGuide();
    drawHand();
    drawAnimation();
    drawTooltip();
}

void BattleHUDRenderer::drawBackground() const {
    DrawRectangleGradientV(0, 0, static_cast<int>(app::kScreenWidth), 400, Color{26, 22, 40, 255},
                           Color{44, 36, 54, 255});
    DrawRectangleGradientV(0, 400, static_cast<int>(app::kScreenWidth), 320, Color{36, 30, 40, 255},
                           Color{14, 12, 18, 255});
    for (int i = 0; i < 9; ++i) {  // dungeon pillars
        const float x = 40.0f + 150.0f * static_cast<float>(i);
        DrawRectangleGradientV(static_cast<int>(x), 50, 26, 350, Color{50, 44, 66, 160}, Color{30, 26, 40, 40});
    }
    DrawEllipse(240, 380, 130, 18, Color{0, 0, 0, 90});
}

void BattleHUDRenderer::drawTopBar() const {
    const core::CombatEngine& engine = battle_.engine();
    DrawRectangle(0, 0, static_cast<int>(app::kScreenWidth), 48, Color{12, 12, 20, 230});
    DrawLine(0, 48, static_cast<int>(app::kScreenWidth), 48, theme::panelBorder);
    std::string turnLabel;
    Color turnColor = theme::gold;
    switch (engine.phase()) {
        case core::BattlePhase::Victory:
            turnLabel = app::text::kVictory;
            break;
        case core::BattlePhase::Defeat:
            turnLabel = app::text::kDefeat;
            turnColor = theme::bad;
            break;
        case core::BattlePhase::PlayerTurn:
        case core::BattlePhase::NotStarted:
            turnLabel = std::string(app::text::kPlayerTurn) + " — lượt " + std::to_string(engine.turnCount());
            break;
        case core::BattlePhase::EnemyTurn:
            turnLabel = std::string(app::text::kEnemyTurn) + " — lượt " + std::to_string(engine.turnCount());
            turnColor = theme::bad;
            break;
    }
    draw::text(res_, FontRole::Body, turnLabel, Vector2{16, 12}, turnColor);
    const core::Player& player = engine.player();
    draw::text(res_, FontRole::Body, std::string(app::text::kGold) + ": " + std::to_string(player.gold()),
               Vector2{330, 12}, theme::gold);
    std::string relics = std::string(app::text::kRelic) + ":";
    for (std::size_t i = 0; i < player.relicCount(); ++i) {
        relics += (i == 0 ? " " : ", ") + player.relicAt(i).name();
    }
    if (player.relicCount() == 0) {
        relics += " —";
    }
    draw::text(res_, FontRole::Small, relics, Vector2{470, 15}, theme::accent);
    draw::text(res_, FontRole::Small, "ESC: Tạm dừng  •  E: Kết thúc lượt  •  1–9: chọn thẻ",
               Vector2{app::kScreenWidth - 410.0f, 15}, theme::textDim);
}

void BattleHUDRenderer::drawPotions() const {
    const core::CombatEngine& engine = battle_.engine();
    const core::Player& player = engine.player();
    const auto& input = battle_.input();
    draw::text(res_, FontRole::Small, app::text::kPotions, Vector2{20, 112}, theme::textDim);
    for (int s = 0; s < player.potionSlots(); ++s) {
        const auto slot = static_cast<std::size_t>(s);
        const app::Rect r = battle_.layout().potionSlot(slot);
        const bool targeting = input.targetingPotion() == slot;
        DrawRectangleRounded(draw::rl(r), 0.25f, 6, Color{30, 30, 44, 255});
        DrawRectangleRoundedLinesEx(draw::rl(r), 0.25f, 6, targeting ? 3.0f : 1.5f,
                                    targeting ? theme::gold : theme::panelBorder);
        if (const core::Potion* potion = player.potionAt(slot)) {
            // Offensive potions (aimed at enemies) red, the rest green; grey outside the player's turn.
            const Color kind = potion->targeting() == core::Targeting::Self ? theme::good : theme::bad;
            const Color liquid = engine.canUsePotions() ? kind : theme::textDim;
            const Vector2 c{r.x + r.width / 2.0f, r.y + r.height / 2.0f + 5.0f};
            DrawCircleV(c, 14.0f, liquid);
            DrawRectangleV(Vector2{c.x - 5, c.y - 24}, Vector2{10, 12}, liquid);
            DrawRectangleV(Vector2{c.x - 7, c.y - 27}, Vector2{14, 4}, Color{150, 110, 70, 255});
        }
    }
}

void BattleHUDRenderer::drawHealth(const core::Combatant& who, const app::Rect& box, core::Side side,
                                   std::size_t enemyIndex) const {
    const int hp = shownHp(who, side, enemyIndex);
    const app::Rect bar{box.x + 10.0f, box.y + box.height + 8.0f, box.width - 20.0f, 20.0f};
    draw::bar(bar, hp, who.maxHp(), theme::hp, theme::hpBack);
    draw::textInBox(res_, FontRole::Small, std::to_string(hp) + "/" + std::to_string(who.maxHp()), bar,
                    theme::text);
    const int block = battle_.hudView().shownBlock(side, enemyIndex);
    if (block > 0) {
        const Vector2 c{bar.x - 2.0f, bar.y + 8.0f};
        drawShield(c, 15.0f, theme::block);
        draw::textCentered(res_, FontRole::Small, std::to_string(block), Vector2{c.x, c.y + 2.0f}, theme::text);
    }
    draw::textCentered(res_, FontRole::Body, who.name(), Vector2{box.x + box.width / 2.0f, bar.y + 36.0f},
                       theme::text);
    drawStatuses(side, enemyIndex, Vector2{box.x + 6.0f, bar.y + 52.0f});
}

int BattleHUDRenderer::shownHp(const core::Combatant& who, core::Side side, std::size_t enemyIndex) const {
    // The engine has already resolved the turn; add back the damage whose animation has not played yet.
    const int hp = who.currentHp() + battle_.hudView().queue().pendingHpLoss(side, enemyIndex);
    return std::clamp(hp, 0, who.maxHp());
}

void BattleHUDRenderer::drawStatuses(core::Side side, std::size_t enemyIndex, Vector2 topLeft) const {
    float x = topLeft.x;
    for (const app::VisualEventQueue::StatusChip& status : battle_.hudView().shownStatuses(side, enemyIndex)) {
        const std::string label = app::text::of(status.type) + " " + std::to_string(status.stacks);
        const float w = draw::measure(res_, FontRole::Small, label).x + 14.0f;
        const Rectangle chip{x, topLeft.y, w, 24.0f};
        DrawRectangleRounded(chip, 0.5f, 6, Fade(statusColor(status.type), 0.85f));
        draw::textCentered(res_, FontRole::Small, label, Vector2{chip.x + w / 2.0f, chip.y + 12.0f}, theme::text);
        x += w + 6.0f;
    }
}

void BattleHUDRenderer::drawPlayer() const {
    const core::Player& player = battle_.engine().player();
    const app::Rect r = battle_.layout().player();
    const Vector2 shake = shakeFor(core::Side::Player, 0);
    const float cx = r.x + r.width / 2.0f + shake.x;
    const float base = r.y + r.height;
    const float bob = 3.0f * std::sin(time_ * 2.0f);
    // A simple armoured knight.
    DrawRectangleRounded(Rectangle{cx - 34, base - 120 + bob, 68, 100}, 0.3f, 6, Color{120, 130, 150, 255});
    DrawRectangleRounded(Rectangle{cx - 26, base - 165 + bob, 52, 50}, 0.4f, 6, Color{160, 170, 190, 255});
    DrawRectangle(static_cast<int>(cx - 18), static_cast<int>(base - 146 + bob), 36, 7, Color{30, 30, 40, 255});
    DrawRectangle(static_cast<int>(cx - 26), static_cast<int>(base - 22), 20, 22, Color{80, 86, 100, 255});
    DrawRectangle(static_cast<int>(cx + 6), static_cast<int>(base - 22), 20, 22, Color{80, 86, 100, 255});
    DrawLineEx(Vector2{cx + 40, base - 60 + bob}, Vector2{cx + 80, base - 170 + bob}, 6.0f, Color{210, 215, 230, 255});
    DrawLineEx(Vector2{cx + 28, base - 74 + bob}, Vector2{cx + 56, base - 62 + bob}, 6.0f, theme::gold);
    drawShield(Vector2{cx - 46, base - 90 + bob}, 22.0f, Color{120, 60, 60, 255});
    drawHealth(player, r, core::Side::Player, 0);
}

void BattleHUDRenderer::drawIntent(std::size_t enemyIndex, const app::Rect& box) const {
    const core::CombatEngine& engine = battle_.engine();
    const core::Intent& intent = engine.enemy(enemyIndex).nextIntent();
    const Vector2 c{box.x + box.width / 2.0f, box.y - 28.0f};
    std::string value;
    if (intent.hasAttack()) {
        drawSword(Vector2{c.x - 22, c.y}, 12.0f, theme::bad);
        value = std::to_string(engine.previewIntentDamage(enemyIndex));
        if (intent.hits() > 1) {
            value += "×" + std::to_string(intent.hits());
        }
    }
    if (intent.block() > 0) {
        drawShield(Vector2{intent.hasAttack() ? c.x + 40 : c.x - 22, c.y - 4}, 11.0f, theme::block);
        if (!intent.hasAttack()) {
            value = std::to_string(intent.block());
        }
    }
    if (!intent.hasAttack() && intent.block() == 0) {
        const bool buff = intent.type() == core::IntentType::Buff;
        drawArrow(Vector2{c.x - 22, c.y}, 10.0f, buff, buff ? theme::energy : Color{170, 110, 220, 255});
    }
    if (!value.empty()) {
        draw::text(res_, FontRole::Heading, value, Vector2{c.x - 4, c.y - 17}, theme::text);
    }
    draw::textCentered(res_, FontRole::Small, app::text::of(intent.type()), Vector2{c.x, c.y - 30.0f}, theme::textDim);
}

void BattleHUDRenderer::drawEnemies() const {
    const core::CombatEngine& engine = battle_.engine();
    const auto& queue = battle_.hudView().queue();
    const auto* event = queue.current();
    const std::size_t count = engine.enemyCount();
    for (std::size_t i = 0; i < count; ++i) {
        const core::Enemy& enemy = engine.enemy(i);
        const bool dying = event != nullptr && event->kind == Kind::EnemyDefeated && event->side == core::Side::Enemy &&
                           event->enemyIndex == i;
        // A defeated enemy stays on screen until its defeat animation has played.
        const bool defeatQueued = queue.hasPending(Kind::EnemyDefeated, core::Side::Enemy, i);
        if (!enemy.isAlive() && !dying && !defeatQueued) {
            continue;
        }
        const float alpha = dying ? 1.0f - queue.progress() : 1.0f;
        const app::Rect r = battle_.layout().enemy(i, count);
        const Vector2 shake = shakeFor(core::Side::Enemy, i);
        const bool hovered = battle_.input().hoveredEnemy() == i && battle_.input().mode() != app::BattleInputController::Mode::Idle;
        const float cx = r.x + r.width / 2.0f + shake.x;
        const float base = r.y + r.height;
        const float squash = 4.0f * std::sin(time_ * 3.0f + static_cast<float>(i));
        const bool enraged = battle_.hudView().enemyPhase(i) >= 2 &&
                             !queue.hasPending(Kind::BossPhase, core::Side::Enemy, i);
        if (enraged) {
            DrawCircleV(Vector2{cx, base - 60}, 92.0f + 6.0f * std::sin(time_ * 5.0f),
                        Fade(theme::bad, (0.22f + 0.08f * std::sin(time_ * 5.0f)) * alpha));
        }
        DrawEllipse(static_cast<int>(cx), static_cast<int>(base), 70, 12, Fade(BLACK, 0.35f * alpha));
        const Color body = Fade(enemyColor(enemy.id()), alpha);
        DrawEllipse(static_cast<int>(cx), static_cast<int>(base - 60 - squash / 2), 66 + squash,
                    70 - squash, body);
        DrawCircleV(Vector2{cx - 20, base - 80}, 10, Fade(RAYWHITE, alpha));
        DrawCircleV(Vector2{cx + 20, base - 80}, 10, Fade(RAYWHITE, alpha));
        DrawCircleV(Vector2{cx - 18, base - 78}, 5, Fade(enraged ? theme::bad : BLACK, alpha));
        DrawCircleV(Vector2{cx + 22, base - 78}, 5, Fade(enraged ? theme::bad : BLACK, alpha));
        DrawLineEx(Vector2{cx - 30, base - 96}, Vector2{cx - 10, base - 90}, 4.0f, Fade(BLACK, alpha));
        DrawLineEx(Vector2{cx + 30, base - 96}, Vector2{cx + 10, base - 90}, 4.0f, Fade(BLACK, alpha));
        if (hovered) {
            DrawRectangleRoundedLinesEx(draw::rl(r), 0.1f, 6, 3.0f, theme::gold);
        }
        if (enemy.isAlive()) {
            drawIntent(i, r);
        }
        if (!dying) {
            drawHealth(enemy, r, core::Side::Enemy, i);
        }
        if (enraged && enemy.isAlive()) {
            const float w = draw::measure(res_, FontRole::Small, app::text::kBossPhase2).x + 18.0f;
            const Rectangle chip{r.x + r.width / 2.0f - w / 2.0f, base + 90.0f, w, 24.0f};
            DrawRectangleRounded(chip, 0.5f, 6, theme::bad);
            draw::textCentered(res_, FontRole::Small, app::text::kBossPhase2,
                               Vector2{chip.x + w / 2.0f, chip.y + 12.0f}, theme::text);
        }
    }
}

void BattleHUDRenderer::drawPilesAndEnergy() const {
    const core::CombatEngine& engine = battle_.engine();
    const core::DeckManager& deck = engine.deck();
    const app::BattleLayout& layout = battle_.layout();

    const app::Rect drawRect = layout.drawPile();
    draw::panel(drawRect, Color{40, 50, 80, 255});
    draw::textInBox(res_, FontRole::Heading, std::to_string(deck.size(core::Pile::Draw)), drawRect, theme::text);
    draw::textCentered(res_, FontRole::Small, app::text::kDrawPile,
                       Vector2{drawRect.x + drawRect.width / 2.0f, drawRect.y - 12.0f}, theme::textDim);

    const app::Rect discardRect = layout.discardPile();
    draw::panel(discardRect, Color{70, 40, 50, 255});
    draw::textInBox(res_, FontRole::Heading, std::to_string(deck.size(core::Pile::Discard)), discardRect, theme::text);
    draw::textCentered(res_, FontRole::Small, app::text::kDiscardPile,
                       Vector2{discardRect.x + discardRect.width / 2.0f, discardRect.y - 12.0f}, theme::textDim);
    draw::textCentered(res_, FontRole::Small, pileLabel(app::text::kExhaustPile, deck.size(core::Pile::Exhaust)),
                       Vector2{discardRect.x + discardRect.width / 2.0f - 40.0f, discardRect.y - 36.0f},
                       theme::textDim);

    const core::Player& player = engine.player();
    const Vector2 orb{drawRect.x + drawRect.width / 2.0f + 30.0f, drawRect.y - 90.0f};
    DrawCircleV(orb, 38.0f, Color{60, 34, 10, 255});
    DrawCircleV(orb, 33.0f, player.currentEnergy() > 0 ? theme::energy : theme::textDim);
    draw::textCentered(res_, FontRole::Heading,
                       std::to_string(player.currentEnergy()) + "/" + std::to_string(player.maxEnergy()), orb,
                       Color{40, 20, 6, 255});
    draw::textCentered(res_, FontRole::Small, app::text::kEnergy, Vector2{orb.x, orb.y - 50.0f}, theme::energy);
}

void BattleHUDRenderer::drawEndTurn() const {
    Button button(app::text::kEndTurn, battle_.layout().endTurnButton(), ButtonStyle::Primary);
    button.setEnabled(!battle_.inputLocked());
    app::InputSnapshot hover;
    hover.mouse = mouse_;
    button.handle(hover);
    button.draw(res_);
}

void BattleHUDRenderer::drawHand() const {
    const core::CombatEngine& engine = battle_.engine();
    const core::DeckManager& deck = engine.deck();
    const auto& input = battle_.input();
    const app::BattleLayout& layout = battle_.layout();
    const std::size_t handSize = deck.size(core::Pile::Hand);
    const auto active = input.activeCard();
    const bool dragging = input.mode() == app::BattleInputController::Mode::DraggingCard;

    std::optional<std::size_t> hovered;
    if (input.mode() == app::BattleInputController::Mode::Idle && !battle_.inputLocked()) {
        for (std::size_t i = handSize; i-- > 0;) {
            if (layout.handCard(i, handSize).contains(mouse_)) {
                hovered = i;
                break;
            }
        }
    }
    for (std::size_t i = 0; i < handSize; ++i) {
        if ((dragging && active == i) || hovered == i) {
            continue;  // drawn on top below
        }
        app::Rect r = layout.handCard(i, handSize);
        if (active == i) {
            r.y -= 30.0f;
        }
        CardWidget card(deck.cardAt(core::Pile::Hand, i), r, engine.canPlay(i));
        card.setHighlighted(active == i);
        card.draw(res_);
        draw::textCentered(res_, FontRole::Small, std::to_string(i + 1),
                           Vector2{r.x + r.width / 2.0f, r.y + r.height + 9.0f}, theme::textDim);
    }
    if (hovered) {
        const app::Rect base = layout.handCard(*hovered, handSize);
        const float w = base.width * 1.35f;
        const float h = base.height * 1.35f;
        const app::Rect big{base.x + base.width / 2.0f - w / 2.0f, app::kScreenHeight - h - 8.0f, w, h};
        CardWidget card(deck.cardAt(core::Pile::Hand, *hovered), big, engine.canPlay(*hovered));
        card.draw(res_);
    }
    if (dragging && active && *active < handSize) {
        const app::Vec2 p = input.dragPos();
        const app::Rect r{p.x - layout.kCardWidth / 2.0f, p.y - layout.kCardHeight / 2.0f, layout.kCardWidth,
                          layout.kCardHeight};
        CardWidget card(deck.cardAt(core::Pile::Hand, *active), r, engine.canPlay(*active));
        card.setHighlighted(true);
        card.draw(res_);
    }
}

void BattleHUDRenderer::drawDragGuide() const {
    const auto& input = battle_.input();
    const core::DeckManager& deck = battle_.engine().deck();
    const auto active = input.activeCard();
    const bool cardMode = (input.mode() == app::BattleInputController::Mode::DraggingCard ||
                           input.mode() == app::BattleInputController::Mode::CardSelected) &&
                          active && *active < deck.size(core::Pile::Hand);
    if (cardMode && !deck.cardAt(core::Pile::Hand, *active).requiresTarget()) {
        const float y = battle_.layout().playLineY();
        for (float x = 0.0f; x < app::kScreenWidth; x += 28.0f) {
            DrawLineEx(Vector2{x, y}, Vector2{x + 14.0f, y}, 2.0f, Fade(theme::gold, 0.6f));
        }
        draw::textCentered(res_, FontRole::Small,
                           input.mode() == app::BattleInputController::Mode::CardSelected
                               ? "Nhấn Enter để dùng thẻ"
                               : "Thả phía trên đường này để dùng thẻ",
                           Vector2{app::kScreenWidth / 2.0f, y - 14.0f}, theme::gold);
        return;
    }
    const bool targeting = (cardMode && deck.cardAt(core::Pile::Hand, *active).requiresTarget()) ||
                           input.mode() == app::BattleInputController::Mode::TargetingPotion;
    if (!targeting) {
        return;
    }
    Vector2 from{120.0f, 110.0f};
    if (cardMode) {
        const app::Rect r = battle_.layout().handCard(*active, deck.size(core::Pile::Hand));
        from = Vector2{r.x + r.width / 2.0f, r.y};
        if (input.mode() == app::BattleInputController::Mode::DraggingCard) {
            from = Vector2{input.dragPos().x, input.dragPos().y - battle_.layout().kCardHeight / 2.0f};
        }
    } else if (const auto slot = input.targetingPotion()) {
        const app::Rect r = battle_.layout().potionSlot(*slot);
        from = Vector2{r.x + r.width / 2.0f, r.y + r.height};
    }
    const Vector2 to{mouse_.x, mouse_.y};
    const Vector2 control{(from.x + to.x) / 2.0f, std::min(from.y, to.y) - 120.0f};
    DrawSplineSegmentBezierQuadratic(from, control, to, 5.0f, Fade(theme::gold, 0.8f));
    DrawCircleV(to, 9.0f, theme::gold);
    draw::textCentered(res_, FontRole::Small, "Chọn mục tiêu (chuột phải / ESC để hủy)",
                       Vector2{app::kScreenWidth / 2.0f, 440.0f}, theme::gold);
}

void BattleHUDRenderer::drawAnimation() const {
    const auto& queue = battle_.hudView().queue();
    const auto* event = queue.current();
    if (event == nullptr) {
        return;
    }
    const float t = queue.progress();
    const Vector2 anchor = anchorFor(event->side, event->enemyIndex);
    const Vector2 rise{anchor.x, anchor.y - 50.0f * t};
    const float alpha = 1.0f - t * t;
    switch (event->kind) {
        case Kind::Damage:
            draw::textCentered(res_, FontRole::Title, "-" + std::to_string(event->amount), rise, Fade(theme::bad, alpha));
            return;
        case Kind::Heal:
            draw::textCentered(res_, FontRole::Title, "+" + std::to_string(event->amount), rise,
                               Fade(theme::good, alpha));
            return;
        case Kind::Block:
            draw::textCentered(res_, FontRole::Heading,
                               std::string(app::text::kBlock) + " " + std::to_string(event->amount), rise,
                               Fade(theme::block, alpha));
            return;
        case Kind::DeckReshuffled: {  // toast rising from the draw pile, whose counter has just refilled
            const app::Rect pile = battle_.layout().drawPile();
            draw::textCentered(res_, FontRole::Heading, app::text::kDeckReshuffled,
                               Vector2{pile.x + pile.width / 2.0f + 90.0f, pile.y - 20.0f - 30.0f * t},
                               Fade(theme::gold, alpha));
            return;
        }
        case Kind::TurnStarted:
        case Kind::BossPhase:
        case Kind::BattleEnded: {
            std::string banner;
            Color color = theme::gold;
            if (event->kind == Kind::TurnStarted) {
                banner = event->side == core::Side::Player ? app::text::kPlayerTurn : app::text::kEnemyTurn;
                color = event->side == core::Side::Player ? theme::gold : theme::bad;
            } else if (event->kind == Kind::BossPhase) {
                banner = app::text::kBossPhase;
                color = theme::bad;
            } else {
                const bool won = battle_.hudView().ended() == core::BattleOutcome::Victory;
                banner = won ? app::text::kVictory : app::text::kDefeat;
                color = won ? theme::gold : theme::bad;
            }
            const float a = t < 0.2f ? t / 0.2f : (t > 0.8f ? (1.0f - t) / 0.2f : 1.0f);
            DrawRectangle(0, 270, static_cast<int>(app::kScreenWidth), 90, Fade(BLACK, 0.6f * a));
            draw::textCentered(res_, FontRole::Title, banner, Vector2{app::kScreenWidth / 2.0f, 315.0f}, Fade(color, a));
            return;
        }
        case Kind::CardPlayed:
        case Kind::PotionUsed:
        case Kind::Status:
        case Kind::EnemyDefeated:
            return;
    }
}

void BattleHUDRenderer::drawTooltip() const {
    const core::CombatEngine& engine = battle_.engine();
    // Status explanations (spec term in parentheses) for the chips shown when the pointer is over a combatant.
    auto tipFor = [&](core::Side side, std::size_t enemyIndex, const app::Rect& r) -> std::string {
        if (!r.contains(mouse_)) {
            return {};
        }
        std::string tip;
        for (const app::VisualEventQueue::StatusChip& status : battle_.hudView().shownStatuses(side, enemyIndex)) {
            tip += tip.empty() ? "" : "\n";
            switch (status.type) {
                case core::StatusType::Strength:
                    tip += app::text::strengthTip(status.stacks);
                    break;
                case core::StatusType::Weak:
                    tip += app::text::weakTip(engine.rules().weakMultiplier());
                    break;
                case core::StatusType::Vulnerable:
                    tip += app::text::vulnerableTip(engine.rules().vulnerableMultiplier());
                    break;
            }
        }
        return tip;
    };
    std::string tip = tipFor(core::Side::Player, 0, battle_.layout().player());
    for (std::size_t i = 0; i < engine.enemyCount() && tip.empty(); ++i) {
        if (engine.enemy(i).isAlive()) {
            tip = tipFor(core::Side::Enemy, i, battle_.layout().enemy(i, engine.enemyCount()));
        }
    }
    for (int s = 0; s < engine.player().potionSlots() && tip.empty(); ++s) {
        const auto slot = static_cast<std::size_t>(s);
        const core::Potion* potion = engine.player().potionAt(slot);
        if (potion != nullptr && battle_.layout().potionSlot(slot).contains(mouse_)) {
            tip = potion->name();
            if (const core::PotionDefinition* definition = battle_.potionDefinition(slot)) {
                tip += "\n" + definition->description();
            }
            if (engine.canUsePotions()) {
                tip += std::string("\n") + (potion->targeting() == core::Targeting::SingleEnemy
                                                ? app::text::kPotionTargetHint
                                                : app::text::kPotionUseHint);
            }
        }
    }
    if (tip.empty()) {
        return;
    }
    const auto lines = draw::wrapLines(res_, FontRole::Small, tip, 380.0f);
    float width = 0.0f;
    for (const auto& line : lines) {
        width = std::max(width, draw::measure(res_, FontRole::Small, line).x);
    }
    const float height = static_cast<float>(lines.size()) * 20.0f + 16.0f;
    const app::Rect box{std::min(mouse_.x + 16.0f, app::kScreenWidth - width - 30.0f), mouse_.y + 16.0f,
                        width + 20.0f, height};
    draw::panel(box, Color{20, 20, 30, 240});
    draw::wrapped(res_, FontRole::Small, tip, app::Rect{box.x + 10.0f, box.y + 8.0f, width + 2.0f, height}, theme::text,
                  false);
}

}  // namespace game::ui
