#include "scenes/BattleHUDRenderer.h"

#include "Draw.h"

#include <game/app/UiText.h>
#include <game/core/Card.h>
#include <game/core/CombatEngine.h>
#include <game/core/DeckManager.h>
#include <game/core/Enemy.h>
#include <game/core/Intent.h>
#include <game/core/Player.h>
#include <game/core/Potion.h>
#include <game/core/Relic.h>
#include <game/core/run/IContentCatalog.h>
#include <game/core/run/RunSession.h>

#include <rlgl.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <string>
#include <tuple>

namespace game::ui {

namespace {

using Kind = app::VisualEventQueue::Kind;
using Mode = app::BattleInputController::Mode;

constexpr float kTopBarHeight = 46.0f;
constexpr float kRelicRadius = 15.0f;
constexpr float kStageLabelX = 214.0f;
constexpr float kBigHitShare = 0.12f;  // a hit this large (share of max HP) shakes the screen (view tuning)

BattleBackdrop::Mood moodFor(core::NodeType type) {
    switch (type) {
        case core::NodeType::EliteCombat:
            return BattleBackdrop::Mood::Elite;
        case core::NodeType::Boss:
            return BattleBackdrop::Mood::Boss;
        case core::NodeType::NormalCombat:
        case core::NodeType::EventTreasure:
        case core::NodeType::RestSite:
        case core::NodeType::Shop:
            break;
    }
    return BattleBackdrop::Mood::Normal;
}

EnemyView::Tier tierFor(core::NodeType type) {
    switch (moodFor(type)) {
        case BattleBackdrop::Mood::Elite:
            return EnemyView::Tier::Elite;
        case BattleBackdrop::Mood::Boss:
            return EnemyView::Tier::Boss;
        case BattleBackdrop::Mood::Normal:
            break;
    }
    return EnemyView::Tier::Normal;
}

// Liquid colour of a potion icon by content id (presentation metadata; unknown ids get the default).
Color potionTint(const std::string& id) {
    static const std::map<std::string, Color> kTints{
        {"health_potion", Color{236, 84, 92, 255}},   {"energy_potion", Color{255, 206, 84, 255}},
        {"fire_potion", Color{255, 132, 58, 255}},    {"block_potion", Color{110, 176, 250, 255}},
        {"weak_potion", Color{150, 204, 110, 255}},   {"strength_potion", Color{240, 120, 170, 255}},
    };
    const auto it = kTints.find(id);
    return it == kTints.end() ? theme::accent : it->second;
}

Vector2 centerOf(const app::Rect& r) { return Vector2{r.x + r.width / 2.0f, r.y + r.height / 2.0f}; }

// "Strike ×3" lines of a pile, sorted by name so the draw order stays hidden.
std::string pileSummary(const core::DeckManager& deck, core::Pile pile) {
    std::map<std::string, int> counts;
    for (const core::Card* card : deck.cards(pile)) {
        ++counts[card->title()];
    }
    std::string text;
    for (const auto& [title, count] : counts) {
        text += (text.empty() ? "" : "\n") + title + (count > 1 ? " ×" + std::to_string(count) : "");
    }
    return text.empty() ? "Trống" : text;
}

void countBadge(const ResourceCache& res, Vector2 center, std::size_t count) {
    DrawCircleV(center, 15.0f, theme::ink);
    DrawCircleV(center, 13.0f, Color{52, 46, 70, 255});
    DrawRing(center, 12.0f, 13.5f, 0.0f, 360.0f, 32, theme::gold);
    draw::textCentered(res, FontRole::Label, std::to_string(count), Vector2{center.x, center.y - 1.0f}, theme::text);
}

}  // namespace

BattleHUDRenderer::BattleHUDRenderer(const app::BattleController& battle, const ResourceCache& res,
                                     const core::RunSession& run, const core::IContentCatalog& content)
    : battle_(battle), res_(res), run_(run), content_(content), backdrop_(moodFor(run.currentNode().nodeType()), res) {
    fadeIn_.start(0.45f);
}

void BattleHUDRenderer::syncEnemyViews() {
    const core::CombatEngine& engine = battle_.engine();
    if (enemies_.size() == engine.enemyCount()) {
        return;
    }
    enemies_.clear();
    for (std::size_t i = 0; i < engine.enemyCount(); ++i) {
        enemies_.emplace_back(engine.enemy(i).id(), tierFor(run_.currentNode().nodeType()));
    }
}

// True only while the enemies' actions are still playing out (not during the player's own turn banner).
bool BattleHUDRenderer::enemyActing() const {
    return battle_.engine().phase() == core::BattlePhase::EnemyTurn ||
           battle_.hudView().queue().hasPending(Kind::TurnStarted, core::Side::Player, 0);
}

bool BattleHUDRenderer::enemyShown(std::size_t enemyIndex) const {
    const auto& queue = battle_.hudView().queue();
    const auto* event = queue.current();
    const bool dying = event != nullptr && event->kind == Kind::EnemyDefeated && event->side == core::Side::Enemy &&
                       event->enemyIndex == enemyIndex;
    return battle_.engine().enemy(enemyIndex).isAlive() || dying ||
           queue.hasPending(Kind::EnemyDefeated, core::Side::Enemy, enemyIndex);
}

int BattleHUDRenderer::shownHp(const core::Combatant& who, core::Side side, std::size_t enemyIndex) const {
    // The engine has already resolved the turn; add back the damage whose animation has not played yet.
    const int hp = who.currentHp() + battle_.hudView().queue().pendingHpLoss(side, enemyIndex);
    return std::clamp(hp, 0, who.maxHp());
}

const CombatantView& BattleHUDRenderer::viewFor(core::Side side, std::size_t enemyIndex) const {
    if (side == core::Side::Enemy && enemyIndex < enemies_.size()) {
        return enemies_[enemyIndex];
    }
    return hero_;
}

CombatantFrame BattleHUDRenderer::frameFor(core::Side side, std::size_t enemyIndex) const {
    const core::CombatEngine& engine = battle_.engine();
    const auto& queue = battle_.hudView().queue();
    CombatantFrame frame;
    frame.time = time_;
    const core::Combatant* who = &engine.player();
    if (side == core::Side::Player) {
        frame.box = battle_.layout().player();
    } else {
        who = &engine.enemy(enemyIndex);
        frame.box = battle_.layout().enemy(enemyIndex, engine.enemyCount());
        frame.targeted = battle_.input().mode() != Mode::Idle && battle_.input().hoveredEnemy() == enemyIndex;
        const auto* event = queue.current();
        if (event != nullptr && event->kind == Kind::EnemyDefeated && event->side == side && event->enemyIndex == enemyIndex) {
            frame.alpha = 1.0f - queue.progress();
        }
    }
    frame.name = who->name();
    frame.hp = shownHp(*who, side, enemyIndex);
    frame.maxHp = who->maxHp();
    frame.block = battle_.hudView().shownBlock(side, enemyIndex);
    frame.statuses = battle_.hudView().shownStatuses(side, enemyIndex);
    return frame;
}

Vector2 BattleHUDRenderer::anchorFor(core::Side side, std::size_t enemyIndex) const {
    const CombatantFrame frame = frameFor(side, enemyIndex);
    const Vector2 c = viewFor(side, enemyIndex).figureCenter(frame);
    return Vector2{c.x, c.y - 30.0f};
}

void BattleHUDRenderer::update(float dtSeconds) {
    time_ += dtSeconds;
    syncEnemyViews();
    const core::CombatEngine& engine = battle_.engine();
    const app::VisualEventQueue& queue = battle_.hudView().queue();
    if (queue.startedCount() != seenStarted_) {
        seenStarted_ = queue.startedCount();
        if (const VisualEvent* event = queue.current()) {
            onEventStarted(*event);
        }
    }
    hero_.update(dtSeconds, shownHp(engine.player(), core::Side::Player, 0));
    bool enraged = false;  // a boss in phase 2 whose banner has played: the room turns red with it
    for (std::size_t i = 0; i < enemies_.size(); ++i) {
        enemies_[i].update(dtSeconds, shownHp(engine.enemy(i), core::Side::Enemy, i));
        const bool phase2 = battle_.hudView().enemyPhase(i) >= 2 && !queue.hasPending(Kind::BossPhase, core::Side::Enemy, i);
        enemies_[i].setEnraged(phase2);
        enraged = enraged || phase2;
    }
    backdrop_.setEnraged(enraged);
    backdrop_.update(dtSeconds);
    // The new hand is dealt only once the enemy turn has finished playing out on screen.
    hand_.update(dtSeconds, battle_, mouse_, !queue.hasPending(Kind::TurnStarted, core::Side::Player, 0));
    floating_.update(dtSeconds);
    sparks_.update(dtSeconds);
    shake_.update(dtSeconds);
    fadeIn_.update(dtSeconds);
}

void BattleHUDRenderer::onEventStarted(const VisualEvent& event) {
    const core::CombatEngine& engine = battle_.engine();
    const Vector2 at = anchorFor(event.side, event.enemyIndex);
    fx::ParticleStyle burst;
    switch (event.kind) {
        case Kind::Damage: {
            res_.play(Sfx::Hit);
            const core::Combatant& target = event.side == core::Side::Player
                                                ? static_cast<const core::Combatant&>(engine.player())
                                                : engine.enemy(event.enemyIndex);
            if (event.side == core::Side::Player) {
                hero_.hit();
                if (enemyActing()) {
                    for (std::size_t i = 0; i < enemies_.size(); ++i) {
                        if (enemyShown(i)) {
                            enemies_[i].lunge();
                        }
                    }
                }
            } else if (event.enemyIndex < enemies_.size()) {
                enemies_[event.enemyIndex].hit();
                if (!enemyActing()) {
                    hero_.lunge();
                }
            }
            floating_.add("-" + std::to_string(event.amount), at, theme::bad, FontRole::Title, 0.95f);
            burst.color = Color{255, 214, 170, 255};
            burst.speedMin = 90.0f;
            burst.speedMax = 330.0f;
            burst.gravity = 500.0f;
            burst.lifeMax = 0.55f;
            sparks_.emit(at, 22, burst);
            burst.color = theme::bad;
            sparks_.emit(at, 12, burst);
            if (static_cast<float>(event.amount) >= kBigHitShare * static_cast<float>(target.maxHp())) {
                shakePower_ = std::min(14.0f, 5.0f + static_cast<float>(event.amount) * 0.4f);
                shake_.start(0.35f);
            }
            break;
        }
        case Kind::Heal:
            floating_.add("+" + std::to_string(event.amount), at, theme::good, FontRole::Title, 0.95f);
            burst.color = theme::good;
            burst.speedMin = 30.0f;
            burst.speedMax = 110.0f;
            burst.spreadDeg = 80.0f;
            burst.lifeMax = 1.0f;
            sparks_.emit(Vector2{at.x, at.y + 50.0f}, 20, burst);
            break;
        case Kind::Block:
            if (event.duration > 0.0f) {
                res_.play(Sfx::Block);
                floating_.add("+" + std::to_string(event.amount - event.blockBefore) + " " + app::text::kBlock, at,
                              theme::block, FontRole::Heading, 0.9f);
                burst.color = theme::block;
                burst.speedMin = 40.0f;
                burst.speedMax = 140.0f;
                sparks_.emit(at, 16, burst);
            }
            break;
        case Kind::Status:
            burst.color = theme::accent;
            burst.speedMin = 20.0f;
            burst.speedMax = 90.0f;
            burst.sizeMax = 3.5f;
            sparks_.emit(Vector2{at.x, at.y + 40.0f}, 10, burst);
            break;
        case Kind::CardPlayed:
        case Kind::PotionUsed:
            res_.play(Sfx::Card);
            break;
        case Kind::DeckReshuffled: {
            res_.play(Sfx::Card);
            const Vector2 pile = centerOf(battle_.layout().drawPile());
            floating_.add(app::text::kDeckReshuffled, Vector2{pile.x + 110.0f, pile.y - 40.0f}, theme::gold,
                          FontRole::Label, 1.1f);
            break;
        }
        case Kind::EnemyDefeated:
            res_.play(Sfx::Hit);
            burst.color = Color{220, 210, 240, 255};
            burst.speedMin = 60.0f;
            burst.speedMax = 260.0f;
            burst.lifeMax = 1.0f;
            burst.sizeMax = 6.0f;
            sparks_.emit(at, 46, burst);
            break;
        case Kind::BossPhase:
            burst.color = theme::bad;
            burst.speedMin = 120.0f;
            burst.speedMax = 420.0f;
            burst.lifeMax = 1.1f;
            burst.sizeMax = 6.0f;
            sparks_.emit(at, 70, burst);
            shakePower_ = 16.0f;
            shake_.start(0.7f);
            break;
        case Kind::BattleEnded:
            res_.play(battle_.hudView().ended() == core::BattleOutcome::Victory ? Sfx::Victory : Sfx::Defeat);
            break;
        case Kind::TurnStarted:
            break;
    }
}

void BattleHUDRenderer::draw() const {
    // Only the world layer shakes; the HUD stays put so it remains readable.
    rlPushMatrix();
    if (shake_.active()) {
        const float power = shakePower_ * (1.0f - shake_.t());
        rlTranslatef(power * std::sin(time_ * 71.0f), power * std::cos(time_ * 57.0f), 0.0f);
    }
    backdrop_.draw();
    drawCombatants();
    sparks_.draw();
    backdrop_.drawFront();
    rlPopMatrix();

    drawTopBar();
    drawPotions();
    drawPilesAndEnergy();
    drawEndTurn();
    hand_.draw(res_);
    drawDragGuide();
    floating_.draw(res_);
    drawBanner();
    drawTooltip();
    fadeIn_.draw();
}

void BattleHUDRenderer::drawCombatants() const {
    hero_.draw(res_, frameFor(core::Side::Player, 0));
    for (std::size_t i = 0; i < enemies_.size(); ++i) {
        if (!enemyShown(i)) {
            continue;
        }
        const CombatantFrame frame = frameFor(core::Side::Enemy, i);
        enemies_[i].draw(res_, frame);
        // Intents are the enemies' next moves: shown once their current turn has finished playing out.
        if (battle_.engine().enemy(i).isAlive() && !enemyActing()) {
            drawIntent(i);
        }
        if (battle_.hudView().enemyPhase(i) >= 2 && frame.alpha >= 0.99f &&
            !battle_.hudView().queue().hasPending(Kind::BossPhase, core::Side::Enemy, i)) {
            const app::Rect bar = CombatantView::healthBar(frame.box);
            const float y = CombatantView::statusBadge(frame.box, 0, 1).y + 46.0f;
            draw::pill(res_, FontRole::Small, app::text::kBossPhase2, Vector2{bar.x + bar.width / 2.0f, y},
                       Color{176, 40, 44, 255});
        }
    }
}

app::Rect BattleHUDRenderer::intentBox(std::size_t enemyIndex) const {
    // Above the slot, high enough that the tallest painted figure (the boss) only reaches the intent's lower edge.
    const app::Rect box = battle_.layout().enemy(enemyIndex, battle_.engine().enemyCount());
    return app::Rect{box.x + box.width / 2.0f - 62.0f, box.y - 70.0f, 124.0f, 50.0f};
}

void BattleHUDRenderer::drawIntent(std::size_t enemyIndex) const {
    const core::CombatEngine& engine = battle_.engine();
    const core::Intent& intent = engine.enemy(enemyIndex).nextIntent();
    const app::Rect box = intentBox(enemyIndex);
    const float bob = 4.0f * std::sin(time_ * 2.6f + static_cast<float>(enemyIndex) * 1.3f);
    const float cy = box.y + box.height / 2.0f + bob;

    const char* mainIcon = "intent_unknown";
    Color color = theme::textDim;
    const char* extraIcon = nullptr;
    Color extraColor = theme::text;
    std::string value;
    if (intent.hasAttack()) {
        mainIcon = "intent_attack";
        color = Color{255, 112, 96, 255};
        value = std::to_string(engine.previewIntentDamage(enemyIndex));
        if (intent.hits() > 1) {
            value += "×" + std::to_string(intent.hits());
        }
        if (intent.block() > 0) {
            extraIcon = "intent_block";
            extraColor = theme::block;
        } else if (intent.type() == core::IntentType::AttackBuff) {
            extraIcon = "intent_buff";
            extraColor = theme::strength;
        } else if (intent.type() == core::IntentType::AttackDebuff) {
            extraIcon = "intent_debuff";
            extraColor = theme::vulnerable;
        }
    } else if (intent.block() > 0) {
        mainIcon = "intent_block";
        color = theme::block;
        value = std::to_string(intent.block());
    } else if (intent.type() == core::IntentType::Buff) {
        mainIcon = "intent_buff";
        color = theme::strength;
    } else if (intent.type() == core::IntentType::Debuff) {
        mainIcon = "intent_debuff";
        color = theme::vulnerable;
    }
    const float iconSize = 42.0f;
    const float valueWidth = value.empty() ? 0.0f : draw::measure(res_, FontRole::Heading, value).x + 4.0f;
    const float extraWidth = extraIcon != nullptr ? 26.0f : 0.0f;
    float x = box.x + box.width / 2.0f - (iconSize + valueWidth + extraWidth) / 2.0f;
    draw::radialGlow(Vector2{x + iconSize / 2.0f, cy}, 34.0f, Fade(color, 0.28f));
    draw::iconShaded(res_, mainIcon, Vector2{x + iconSize / 2.0f, cy}, iconSize, theme::lighten(color, 0.35f), color);
    x += iconSize + 4.0f;
    if (!value.empty()) {
        draw::textShadowed(res_, FontRole::Heading, value, Vector2{x + valueWidth / 2.0f - 2.0f, cy}, theme::text);
        x += valueWidth;
    }
    if (extraIcon != nullptr) {
        draw::iconShaded(res_, extraIcon, Vector2{x + 13.0f, cy + 4.0f}, 24.0f, theme::lighten(extraColor, 0.3f), extraColor);
    }
}

std::string BattleHUDRenderer::stageLabel() const {
    return "Tầng " + std::to_string(run_.currentStage()) + "/" + std::to_string(run_.stageCount()) + " · " +
           run_.currentNode().title();
}

Vector2 BattleHUDRenderer::relicCenter(std::size_t index) const {
    // The relic row starts after the stage label, however long the stage title is.
    const float first = std::max(474.0f, kStageLabelX + draw::measure(res_, FontRole::Small, stageLabel()).x + 34.0f);
    return Vector2{first + static_cast<float>(index) * (2.0f * kRelicRadius + 8.0f), kTopBarHeight / 2.0f};
}

void BattleHUDRenderer::drawTopBar() const {
    const core::CombatEngine& engine = battle_.engine();
    const core::Player& player = engine.player();
    const int w = static_cast<int>(app::kScreenWidth);
    DrawRectangleGradientV(0, 0, w, static_cast<int>(kTopBarHeight), Color{30, 26, 42, 245}, Color{14, 12, 22, 245});
    DrawRectangle(0, static_cast<int>(kTopBarHeight) - 2, w, 1, theme::darken(theme::gold, 0.45f));
    DrawRectangleGradientV(0, static_cast<int>(kTopBarHeight), w, 10, Fade(BLACK, 0.45f), Fade(BLACK, 0.0f));
    const float cy = kTopBarHeight / 2.0f - 1.0f;

    draw::iconShaded(res_, "heart", Vector2{28.0f, cy}, 28.0f, Color{255, 120, 120, 255}, Color{200, 50, 60, 255});
    draw::text(res_, FontRole::Label,
               std::to_string(shownHp(player, core::Side::Player, 0)) + "/" + std::to_string(player.maxHp()),
               Vector2{48.0f, cy - 10.0f}, Color{255, 150, 150, 255});
    draw::iconShaded(res_, "coin", Vector2{138.0f, cy}, 26.0f, theme::lighten(theme::gold, 0.3f), theme::darken(theme::gold, 0.2f));
    draw::text(res_, FontRole::Label, std::to_string(player.gold()), Vector2{157.0f, cy - 10.0f}, theme::gold);

    draw::text(res_, FontRole::Small, stageLabel(), Vector2{kStageLabelX, cy - 10.0f}, theme::parchment);

    for (std::size_t i = 0; i < player.relicCount(); ++i) {
        const Vector2 c = relicCenter(i);
        const bool hot = CheckCollisionPointCircle(draw::rl(mouse_), c, kRelicRadius + 2.0f);
        draw::medallion(res_, icons::relic(res_, player.relicAt(i).id()), c, kRelicRadius + (hot ? 2.0f : 0.0f),
                        Color{74, 58, 110, 255}, theme::gold, theme::parchment);
    }

    std::string turn;
    Color turnColor = theme::gold;
    switch (engine.phase()) {
        case core::BattlePhase::Victory:
            turn = app::text::kVictory;
            break;
        case core::BattlePhase::Defeat:
            turn = app::text::kDefeat;
            turnColor = theme::bad;
            break;
        case core::BattlePhase::PlayerTurn:
        case core::BattlePhase::NotStarted:
            if (enemyActing()) {  // the engine is already on the next turn; the screen is still on theirs
                turn = app::text::kEnemyTurn;
                turnColor = theme::bad;
            } else {
                turn = std::string(app::text::kPlayerTurn) + " · " + std::to_string(engine.turnCount());
            }
            break;
        case core::BattlePhase::EnemyTurn:
            turn = std::string(app::text::kEnemyTurn) + " · " + std::to_string(engine.turnCount());
            turnColor = theme::bad;
            break;
    }
    const std::string hints = "ESC tạm dừng  ·  E kết thúc lượt  ·  1–9 chọn thẻ";
    const float hintsWidth = draw::measure(res_, FontRole::Tiny, hints).x;
    draw::text(res_, FontRole::Tiny, hints, Vector2{app::kScreenWidth - hintsWidth - 14.0f, cy - 8.0f}, theme::textDim);
    const float turnWidth = draw::measure(res_, FontRole::Label, turn).x;
    draw::text(res_, FontRole::Label, turn, Vector2{app::kScreenWidth - hintsWidth - turnWidth - 40.0f, cy - 10.0f}, turnColor);
}

void BattleHUDRenderer::drawPotions() const {
    const core::CombatEngine& engine = battle_.engine();
    const core::Player& player = engine.player();
    for (int s = 0; s < player.potionSlots(); ++s) {
        const auto slot = static_cast<std::size_t>(s);
        const app::Rect r = battle_.layout().potionSlot(slot);
        const bool targeting = battle_.input().targetingPotion() == slot;
        const core::Potion* potion = player.potionAt(slot);
        const bool hot = potion != nullptr && r.contains(mouse_);
        draw::PanelStyle socket;
        socket.top = Color{22, 20, 32, 235};
        socket.bottom = Color{40, 36, 56, 235};
        socket.border = targeting ? theme::gold : (hot ? theme::text : Color{96, 86, 122, 255});
        socket.radius = 10.0f;
        socket.shadow = 6.0f;
        draw::panel(r, socket);
        if (targeting) {
            draw::glow(r, 10.0f, theme::gold, 8.0f);
        }
        if (potion != nullptr) {
            const Color liquid = potionTint(potion->id());
            const float alpha = engine.canUsePotions() ? 1.0f : 0.45f;
            const Vector2 c{r.x + r.width / 2.0f, r.y + r.height / 2.0f - (hot ? 2.0f : 0.0f)};
            draw::iconShaded(res_, icons::potion(res_, potion->id()), c, hot ? 42.0f : 38.0f, theme::lighten(liquid, 0.4f),
                             theme::darken(liquid, 0.1f), 0.0f, alpha);
        }
    }
}

void BattleHUDRenderer::drawPilesAndEnergy() const {
    const core::CombatEngine& engine = battle_.engine();
    const core::DeckManager& deck = engine.deck();
    const app::BattleLayout& layout = battle_.layout();

    const Vector2 drawC = centerOf(layout.drawPile());
    draw::artMedallion(res_, art::kCardBack, "deck", drawC, 33.0f, Color{46, 70, 128, 255}, Color{132, 164, 230, 255});
    countBadge(res_, Vector2{drawC.x + 26.0f, drawC.y + 22.0f}, deck.size(core::Pile::Draw));
    const Vector2 discardC = centerOf(layout.discardPile());
    draw::medallion(res_, "discard", discardC, 33.0f, Color{118, 56, 66, 255}, Color{226, 140, 140, 255});
    countBadge(res_, Vector2{discardC.x - 26.0f, discardC.y + 22.0f}, deck.size(core::Pile::Discard));
    const Vector2 exhaustC = centerOf(layout.exhaustPile());
    draw::medallion(res_, "exhaust", exhaustC, 19.0f, Color{70, 62, 84, 255}, Color{150, 140, 170, 255});
    draw::textShadowed(res_, FontRole::Small, std::to_string(deck.size(core::Pile::Exhaust)),
                       Vector2{exhaustC.x - 30.0f, exhaustC.y}, theme::textDim);

    // Energy orb: glows while there is energy left.
    const core::Player& player = engine.player();
    const app::Vec2 orbAt = layout.energyOrb();
    const Vector2 orb{orbAt.x, orbAt.y};
    const bool charged = player.currentEnergy() > 0;
    const Color core = charged ? theme::energy : Color{110, 106, 120, 255};
    if (charged) {
        draw::radialGlow(orb, 70.0f + 5.0f * std::sin(time_ * 3.0f), Fade(theme::energy, 0.34f));
    }
    DrawCircleV(Vector2{orb.x, orb.y + 4.0f}, 44.0f, Fade(BLACK, 0.5f));
    DrawCircleV(orb, 43.0f, theme::ink);
    DrawCircleV(orb, 40.5f, theme::lighten(core, 0.45f));
    DrawCircleGradient(Vector2{orb.x, orb.y - 8.0f}, 37.0f, theme::lighten(core, 0.2f), theme::darken(core, 0.45f));
    if (charged) {
        // Slow swirl inside the orb.
        for (int i = 0; i < 3; ++i) {
            const float a = time_ * 0.9f + static_cast<float>(i) * 2.1f;
            DrawCircleV(Vector2{orb.x + std::cos(a) * 17.0f, orb.y + std::sin(a) * 15.0f}, 9.0f, Fade(WHITE, 0.10f));
        }
    }
    DrawEllipse(static_cast<int>(orb.x - 9.0f), static_cast<int>(orb.y - 21.0f), 17.0f, 8.0f, Fade(WHITE, 0.32f));
    draw::textShadowed(res_, FontRole::Heading,
                       std::to_string(player.currentEnergy()) + "/" + std::to_string(player.maxEnergy()),
                       Vector2{orb.x, orb.y + 1.0f}, WHITE);
}

void BattleHUDRenderer::drawEndTurn() const {
    const core::CombatEngine& engine = battle_.engine();
    const app::Rect r = battle_.layout().endTurnButton();
    const bool enabled = !battle_.inputLocked();
    const bool hot = enabled && r.contains(mouse_);
    bool anyPlayable = false;
    for (std::size_t i = 0; i < engine.deck().size(core::Pile::Hand) && !anyPlayable; ++i) {
        anyPlayable = engine.canPlay(i);
    }
    draw::PanelStyle style;
    style.radius = 14.0f;
    style.borderWidth = 2.5f;
    if (enabled) {
        const Color base = hot ? Color{250, 190, 80, 255} : Color{214, 150, 52, 255};
        style.top = theme::lighten(base, 0.25f);
        style.bottom = theme::darken(base, 0.32f);
        style.border = Color{255, 232, 160, 255};
        if (!anyPlayable) {
            // Nothing left to play: the button calls for attention.
            const float pulse = 0.5f + 0.5f * std::sin(time_ * 5.0f);
            draw::glow(r, 14.0f, Fade(theme::gold, 0.55f + 0.45f * pulse), 8.0f + 8.0f * pulse);
        }
    } else {
        style.top = Color{58, 54, 70, 255};
        style.bottom = Color{36, 34, 46, 255};
        style.border = Color{86, 82, 100, 255};
    }
    draw::panel(r, style);
    const std::string label = enemyActing() ? app::text::kEnemyTurn : app::text::kEndTurn;
    const Vector2 c{r.x + r.width / 2.0f - 10.0f, r.y + r.height / 2.0f - 1.0f};
    if (enabled) {
        draw::textCentered(res_, FontRole::Body, label, Vector2{c.x + 1.0f, c.y + 1.0f}, Fade(WHITE, 0.35f));
        draw::textCentered(res_, FontRole::Body, label, c, theme::ink);
    } else {
        draw::textCentered(res_, FontRole::Body, label, c, theme::textDim);
    }
    const Vector2 key{r.x + r.width - 22.0f, r.y + r.height / 2.0f};
    DrawCircleV(key, 12.0f, Fade(theme::ink, enabled ? 0.75f : 0.4f));
    draw::textCentered(res_, FontRole::Small, "E", Vector2{key.x, key.y - 1.0f}, enabled ? theme::gold : theme::textDim);
}

void BattleHUDRenderer::drawDragGuide() const {
    const auto& input = battle_.input();
    const core::DeckManager& deck = battle_.engine().deck();
    const auto active = input.activeCard();
    const bool cardMode = (input.mode() == Mode::DraggingCard || input.mode() == Mode::CardSelected) && active &&
                          *active < deck.size(core::Pile::Hand);
    if (cardMode && !deck.cardAt(core::Pile::Hand, *active).requiresTarget()) {
        const float y = battle_.layout().playLineY();
        const bool armed = input.mode() == Mode::DraggingCard && input.dragPos().y < y;
        const Color color = armed ? theme::good : theme::gold;
        DrawRectangleGradientV(0, static_cast<int>(y) - 70, static_cast<int>(app::kScreenWidth), 70, Fade(color, 0.0f),
                               Fade(color, armed ? 0.22f : 0.10f));
        for (float x = 6.0f; x < app::kScreenWidth; x += 30.0f) {
            DrawLineEx(Vector2{x, y}, Vector2{x + 16.0f, y}, 2.0f, Fade(color, 0.75f));
        }
        const char* hint = input.mode() == Mode::CardSelected ? "Nhấn Enter để dùng thẻ"
                                                               : (armed ? "Thả ra để dùng thẻ" : "Kéo lên trên đường này để dùng thẻ");
        draw::pill(res_, FontRole::Small, hint, Vector2{app::kScreenWidth / 2.0f, kTopBarHeight + 26.0f},
                   Color{30, 28, 42, 230}, color);
        return;
    }
    const bool targeting = cardMode || input.mode() == Mode::TargetingPotion;
    if (!targeting) {
        return;
    }
    Vector2 from{120.0f, 110.0f};
    if (cardMode) {
        if (const auto top = hand_.activeCardTop()) {
            from = *top;
        }
    } else if (const auto slot = input.targetingPotion()) {
        const app::Rect r = battle_.layout().potionSlot(*slot);
        from = Vector2{r.x + r.width / 2.0f, r.y + r.height};
    }
    // Curved arrow made of growing beads, StS-style; red once it points at an enemy.
    const bool locked = input.hoveredEnemy().has_value();
    const Color color = locked ? Color{255, 96, 80, 255} : Color{236, 222, 190, 255};
    const Vector2 to{mouse_.x, mouse_.y};
    const float span = std::hypot(to.x - from.x, to.y - from.y);
    const Vector2 control{from.x + (to.x - from.x) * 0.2f,
                          std::max(kTopBarHeight + 14.0f, std::min(from.y, to.y) - std::min(140.0f, span * 0.45f))};
    const auto pointAt = [&](float t) {
        const float u = 1.0f - t;
        return Vector2{u * u * from.x + 2.0f * u * t * control.x + t * t * to.x,
                       u * u * from.y + 2.0f * u * t * control.y + t * t * to.y};
    };
    const int beads = std::clamp(static_cast<int>(span / 20.0f), 10, 44);  // even spacing whatever the distance
    for (int i = 0; i < beads; ++i) {
        const float t = (static_cast<float>(i) + std::fmod(time_ * 1.6f, 1.0f)) / static_cast<float>(beads);
        const Vector2 p = pointAt(t * 0.94f);
        const float radius = 3.5f + 6.0f * t;
        DrawCircleV(p, radius + 2.0f, Fade(theme::ink, 0.7f));
        DrawCircleV(p, radius, Fade(color, 0.55f + 0.45f * t));
    }
    // Arrowhead along the curve's end direction (both windings, so face culling cannot hide it).
    const Vector2 before = pointAt(0.9f);
    const float length = std::max(1.0f, std::hypot(to.x - before.x, to.y - before.y));
    const Vector2 dir{(to.x - before.x) / length, (to.y - before.y) / length};
    const Vector2 side{-dir.y, dir.x};
    const auto head = [&](float tipAhead, float back, float halfWidth, Color fill) {
        const Vector2 tip{to.x + dir.x * tipAhead, to.y + dir.y * tipAhead};
        const Vector2 left{to.x - dir.x * back + side.x * halfWidth, to.y - dir.y * back + side.y * halfWidth};
        const Vector2 right{to.x - dir.x * back - side.x * halfWidth, to.y - dir.y * back - side.y * halfWidth};
        DrawTriangle(tip, left, right, fill);
        DrawTriangle(tip, right, left, fill);
    };
    head(14.0f, 22.0f, 20.0f, theme::ink);
    head(9.0f, 19.0f, 15.0f, color);
    if (!locked) {
        draw::pill(res_, FontRole::Small, "Chọn mục tiêu  ·  chuột phải / ESC để hủy",
                   Vector2{app::kScreenWidth / 2.0f, kTopBarHeight + 26.0f}, Color{30, 28, 42, 230}, theme::gold);
    }
}

void BattleHUDRenderer::drawBanner() const {
    const auto& queue = battle_.hudView().queue();
    const auto* event = queue.current();
    if (event == nullptr || (event->kind != Kind::TurnStarted && event->kind != Kind::BossPhase && event->kind != Kind::BattleEnded)) {
        return;
    }
    std::string title;
    std::string subtitle;
    Color color = theme::gold;
    if (event->kind == Kind::TurnStarted) {
        const bool mine = event->side == core::Side::Player;
        title = mine ? app::text::kPlayerTurn : app::text::kEnemyTurn;
        subtitle = "Lượt " + std::to_string(event->amount);
        color = mine ? theme::gold : theme::bad;
    } else if (event->kind == Kind::BossPhase) {
        title = app::text::kBossPhase;
        subtitle = app::text::kBossPhase2;
        color = theme::bad;
    } else {
        const bool won = battle_.hudView().ended() == core::BattleOutcome::Victory;
        title = won ? app::text::kVictory : app::text::kDefeat;
        color = won ? theme::gold : theme::bad;
    }
    // Slides in from the left, rests, leaves to the right.
    const float t = queue.progress();
    const float in = ease::outCubic(ease::clamp01(t / 0.22f));
    const float out = ease::inQuad(ease::clamp01((t - 0.8f) / 0.2f));
    const float alpha = in * (1.0f - out);
    const float x = app::kScreenWidth / 2.0f - (1.0f - in) * 360.0f + out * 360.0f;
    const int w = static_cast<int>(app::kScreenWidth);
    const int half = w / 2;
    const Color band = Fade(theme::ink, 0.78f * alpha);
    const Color clear = Fade(theme::ink, 0.0f);
    DrawRectangleGradientH(0, 262, half, 104, clear, band);
    DrawRectangleGradientH(half, 262, half, 104, band, clear);
    DrawRectangleGradientH(0, 262, half, 2, Fade(color, 0.0f), Fade(color, alpha));
    DrawRectangleGradientH(half, 262, half, 2, Fade(color, alpha), Fade(color, 0.0f));
    DrawRectangleGradientH(0, 364, half, 2, Fade(color, 0.0f), Fade(color, alpha));
    DrawRectangleGradientH(half, 364, half, 2, Fade(color, alpha), Fade(color, 0.0f));
    draw::textShadowed(res_, FontRole::Title, title, Vector2{x, subtitle.empty() ? 314.0f : 304.0f}, Fade(color, alpha));
    if (!subtitle.empty()) {
        draw::textCentered(res_, FontRole::Small, subtitle, Vector2{x, 346.0f}, Fade(theme::parchment, alpha));
    }
}

bool BattleHUDRenderer::relicTooltip() const {
    const core::Player& player = battle_.engine().player();
    for (std::size_t i = 0; i < player.relicCount(); ++i) {
        const Vector2 c = relicCenter(i);
        if (CheckCollisionPointCircle(draw::rl(mouse_), c, kRelicRadius + 2.0f)) {
            const core::Relic& relic = player.relicAt(i);
            draw::tooltip(res_, relic.name(), content_.relic(relic.id()).description(), mouse_);
            return true;
        }
    }
    return false;
}

bool BattleHUDRenderer::potionTooltip() const {
    const core::CombatEngine& engine = battle_.engine();
    for (int s = 0; s < engine.player().potionSlots(); ++s) {
        const auto slot = static_cast<std::size_t>(s);
        const core::Potion* potion = engine.player().potionAt(slot);
        if (potion == nullptr || !battle_.layout().potionSlot(slot).contains(mouse_)) {
            continue;
        }
        std::string body;
        if (const core::PotionDefinition* definition = battle_.potionDefinition(slot)) {
            body = definition->description();
        }
        if (engine.canUsePotions()) {
            body += std::string(body.empty() ? "" : "\n") + (potion->targeting() == core::Targeting::SingleEnemy
                                                                  ? app::text::kPotionTargetHint
                                                                  : app::text::kPotionUseHint);
        }
        draw::tooltip(res_, potion->name(), body, mouse_, potionTint(potion->id()));
        return true;
    }
    return false;
}

bool BattleHUDRenderer::intentTooltip() const {
    const core::CombatEngine& engine = battle_.engine();
    if (enemyActing()) {
        return false;
    }
    for (std::size_t i = 0; i < engine.enemyCount(); ++i) {
        if (!engine.enemy(i).isAlive() || !intentBox(i).contains(mouse_)) {
            continue;
        }
        const core::Intent& intent = engine.enemy(i).nextIntent();
        std::string body;
        const auto line = [&body](const std::string& text) { body += (body.empty() ? "" : "\n") + text; };
        if (intent.hasAttack()) {
            // The number comes from the engine (Strength, Weak, Vulnerable already applied).
            line("Gây " + std::to_string(engine.previewIntentDamage(i)) + " sát thương" +
                 (intent.hits() > 1 ? " × " + std::to_string(intent.hits()) + " đòn." : "."));
        }
        if (intent.block() > 0) {
            line("Nhận " + std::to_string(intent.block()) + " Giáp.");
        }
        for (const core::StatusGrant& grant : intent.statuses()) {
            const std::string what = std::to_string(grant.stacks()) + " " + app::text::of(grant.type());
            line(grant.onSelf() ? "Tự nhận " + what + "." : "Gây " + what + " lên bạn.");
        }
        if (body.empty()) {
            body = "Chưa rõ kẻ địch sẽ làm gì.";
        }
        draw::tooltip(res_, "Ý định: " + app::text::of(intent.type()), body, mouse_);
        return true;
    }
    return false;
}

bool BattleHUDRenderer::statusTooltip() const {
    const core::CombatEngine& engine = battle_.engine();
    const auto tipAt = [&](core::Side side, std::size_t enemyIndex, const app::Rect& box) {
        const auto statuses = battle_.hudView().shownStatuses(side, enemyIndex);
        for (std::size_t i = 0; i < statuses.size(); ++i) {
            if (!CombatantView::statusBadge(box, i, statuses.size()).contains(mouse_)) {
                continue;
            }
            std::string body;
            switch (statuses[i].type) {
                case core::StatusType::Strength:
                    body = app::text::strengthTip(statuses[i].stacks);
                    break;
                case core::StatusType::Weak:
                    body = app::text::weakTip(engine.rules().weakMultiplier());
                    break;
                case core::StatusType::Vulnerable:
                    body = app::text::vulnerableTip(engine.rules().vulnerableMultiplier());
                    break;
            }
            draw::tooltip(res_, app::text::of(statuses[i].type) + " " + std::to_string(statuses[i].stacks), body, mouse_,
                          theme::status(statuses[i].type));
            return true;
        }
        return false;
    };
    if (tipAt(core::Side::Player, 0, battle_.layout().player())) {
        return true;
    }
    for (std::size_t i = 0; i < engine.enemyCount(); ++i) {
        if (engine.enemy(i).isAlive() && tipAt(core::Side::Enemy, i, battle_.layout().enemy(i, engine.enemyCount()))) {
            return true;
        }
    }
    return false;
}

bool BattleHUDRenderer::pileTooltip() const {
    const core::DeckManager& deck = battle_.engine().deck();
    const app::BattleLayout& layout = battle_.layout();
    const std::array<std::tuple<app::Rect, core::Pile, const char*>, 3> piles{{
        {layout.drawPile(), core::Pile::Draw, app::text::kDrawPile},
        {layout.discardPile(), core::Pile::Discard, app::text::kDiscardPile},
        {layout.exhaustPile(), core::Pile::Exhaust, app::text::kExhaustPile},
    }};
    for (const auto& [rect, pile, title] : piles) {
        if (rect.contains(mouse_)) {
            draw::tooltip(res_, std::string(title) + " (" + std::to_string(deck.size(pile)) + ")", pileSummary(deck, pile),
                          mouse_);
            return true;
        }
    }
    const app::Vec2 orb = layout.energyOrb();
    if (CheckCollisionPointCircle(draw::rl(mouse_), Vector2{orb.x, orb.y}, 42.0f)) {
        draw::tooltip(res_, app::text::kEnergy, "Dùng để đánh thẻ. Hồi đầy vào đầu mỗi lượt của bạn.", mouse_, theme::energy);
        return true;
    }
    return false;
}

void BattleHUDRenderer::drawTooltip() const {
    if (battle_.input().mode() == Mode::DraggingCard) {
        return;  // nothing may cover the drop target while dragging
    }
    if (relicTooltip() || potionTooltip() || intentTooltip() || statusTooltip()) {
        return;
    }
    pileTooltip();
}

}  // namespace game::ui
