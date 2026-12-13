#include "scenes/ResultScene.h"

#include "Draw.h"
#include "widgets/CardWidget.h"

#include <game/app/UiText.h>
#include <game/core/Card.h>
#include <game/core/run/RewardService.h>
#include <game/core/run/ScoreCalculator.h>

#include <algorithm>
#include <cmath>
#include <string>

namespace game::ui {

namespace {

constexpr float kCenterX = app::kScreenWidth / 2.0f;
constexpr float kChoiceWidth = 190.0f;
constexpr float kChoiceHeight = 268.0f;
constexpr float kChoiceGap = 46.0f;
constexpr float kChoiceTop = 270.0f;
constexpr std::size_t kDeckColumns = 3;
constexpr std::size_t kDeckRows = 11;

// Number that counts up while its tween runs (the final value is always the controller's).
int counted(int value, float progress) {
    return static_cast<int>(std::lround(static_cast<float>(value) * decor::easeOutCubic(progress)));
}

}  // namespace

ResultScene::ResultScene(app::SceneNavigator& nav, const SceneContext& ctx)
    : UiScene(nav, ctx.res),
      controller_(ctx.services, ctx.run, nav),
      skip_(app::text::kSkipCard, app::Rect{kCenterX - 290.0f, 618.0f, 270.0f, 56.0f}),
      confirm_(app::text::kNext, app::Rect{kCenterX + 20.0f, 618.0f, 270.0f, 56.0f}, ButtonStyle::Primary),
      menu_(app::text::kBackToMenu, app::Rect{kCenterX - 150.0f, 630.0f, 300.0f, 56.0f}, ButtonStyle::Primary),
      clock_(&ctx.services.settings) {
    if (controller_.mode() == app::RewardController::Mode::Reward) {
        hover_.assign(controller_.cardChoices().size(), 0.0f);
    }
}

void ResultScene::onEnter() {
    if (controller_.mode() == app::RewardController::Mode::Summary) {
        res().play(controller_.summary().won() ? Sfx::Victory : Sfx::Defeat);
        return;
    }
    if (controller_.cardChoices().empty()) {
        // The boss reward offers no card: no Skip button, so centre the single "Tiếp tục".
        confirm_.setBounds(app::Rect{kCenterX - 135.0f, 618.0f, 270.0f, 56.0f});
    }
}

app::Rect ResultScene::choiceRect(std::size_t index) const {
    const std::size_t count = controller_.cardChoices().size();
    const float total =
        static_cast<float>(count) * kChoiceWidth + static_cast<float>(count > 0 ? count - 1 : 0) * kChoiceGap;
    const float left = (app::kScreenWidth - total) / 2.0f;
    return app::Rect{left + static_cast<float>(index) * (kChoiceWidth + kChoiceGap), kChoiceTop, kChoiceWidth,
                     kChoiceHeight};
}

float ResultScene::dealt(std::size_t index) const {
    return clock_.progress(0.35f + 0.13f * static_cast<float>(index), 0.45f);
}

void ResultScene::handleInput(const app::InputSnapshot& input) {
    mouse_ = input.mouse;
    if (controller_.mode() == app::RewardController::Mode::Summary) {
        if (clicked(menu_, input) || input.enterPressed) {
            controller_.backToMenu();
        }
        return;
    }
    if (input.leftPressed) {
        for (std::size_t i = 0; i < controller_.cardChoices().size(); ++i) {
            if (choiceRect(i).contains(input.mouse)) {
                res().play(Sfx::Card);
                controller_.chooseCard(i);
                return;
            }
        }
    }
    const bool hasChoices = !controller_.cardChoices().empty();  // the Boss reward offers no card
    if (hasChoices && clicked(skip_, input)) {
        controller_.skipCard();
    } else if (clicked(confirm_, input) || input.enterPressed) {  // Enter = "Tiếp tục" (keyboard)
        res().play(Sfx::Buy);
        controller_.confirm();
    }
}

void ResultScene::update(float dtSeconds) {
    clock_.tick(dtSeconds);
    for (Widget* widget : {static_cast<Widget*>(&skip_), static_cast<Widget*>(&confirm_), static_cast<Widget*>(&menu_)}) {
        widget->update(clock_.step());
    }
    for (std::size_t i = 0; i < hover_.size(); ++i) {
        const float target = choiceRect(i).contains(mouse_) && dealt(i) >= 1.0f ? 1.0f : 0.0f;
        hover_[i] += (target - hover_[i]) * std::min(1.0f, clock_.step() * 14.0f);
    }
}

void ResultScene::draw() const {
    if (controller_.mode() == app::RewardController::Mode::Reward) {
        drawReward();
    } else {
        drawSummary();
    }
    decor::sceneFade(clock_.progress(0.0f, 0.35f));
}

void ResultScene::drawReward() const {
    decor::backdrop(decor::Mood::Victory, clock_.time());
    const core::CombatReward& reward = controller_.reward();
    const float titleIn = decor::easeOutBack(clock_.progress(0.0f, 0.45f));
    decor::titleText(res(), FontRole::Title, app::text::kVictory, Vector2{kCenterX, 62.0f - (1.0f - titleIn) * 30.0f},
                     Color{255, 220, 130, 255}, Color{255, 150, 40, 255});
    decor::shadowText(res(), FontRole::Small, app::text::kReward, Vector2{kCenterX, 108.0f}, theme::textDim);

    // Loot row: gold pickup, plus the elite relic showcase when there is one.
    const core::RelicDefinition* relic = controller_.relic();
    const float lootIn = decor::easeOutCubic(clock_.progress(0.15f, 0.4f));
    const float goldWidth = 240.0f;
    const float relicWidth = 470.0f;
    const float rowWidth = relic != nullptr ? goldWidth + 20.0f + relicWidth : goldWidth;
    const float rowLeft = kCenterX - rowWidth / 2.0f;
    const float rowTop = 128.0f + (1.0f - lootIn) * 16.0f;
    const app::Rect goldBox{rowLeft, rowTop, goldWidth, 84.0f};
    decor::framedPanel(goldBox, theme::gold, lootIn);
    const Vector2 coin{goldBox.x + 46.0f, goldBox.y + 42.0f};
    decor::glow(coin, 44.0f, decor::alpha(theme::gold, 0.35f * lootIn));
    decor::icon(res(), decor::Icon::Coin, Vector2{coin.x + 8.0f, coin.y + 6.0f}, 15.0f, decor::alpha(Color{200, 150, 50, 255}, lootIn));
    decor::icon(res(), decor::Icon::Coin, coin, 18.0f, decor::alpha(theme::gold, lootIn));
    decor::shadowTextAt(res(), FontRole::Heading,
                        "+" + std::to_string(counted(reward.gold(), clock_.progress(0.3f, 0.8f))) + " " + app::text::kGold,
                        Vector2{goldBox.x + 84.0f, goldBox.y + 26.0f}, decor::alpha(theme::gold, lootIn));
    if (relic != nullptr) {
        const app::Rect box{rowLeft + goldWidth + 20.0f, rowTop, relicWidth, 84.0f};
        decor::framedPanel(box, theme::accent, lootIn);
        const Vector2 gem{box.x + 46.0f, box.y + 42.0f};
        decor::glow(gem, 50.0f + 6.0f * std::sin(clock_.time() * 3.0f), decor::alpha(theme::accent, 0.4f * lootIn));
        decor::iconNamed(res(), icons::relic(res(), relic->id()), decor::Icon::Relic, gem, 24.0f,
                         decor::alpha(Color{224, 200, 255, 255}, lootIn));
        draw::text(res(), FontRole::Small, app::text::kRelic, Vector2{box.x + 84.0f, box.y + 9.0f},
                   decor::alpha(theme::textDim, lootIn));
        draw::text(res(), FontRole::Body, relic->name(), Vector2{box.x + 84.0f, box.y + 27.0f},
                   decor::alpha(Color{214, 180, 255, 255}, lootIn));
        draw::wrapped(res(), FontRole::Small, relic->description(), app::Rect{box.x + 84.0f, box.y + 52.0f, box.width - 100.0f, 30.0f},
                      decor::alpha(theme::text, lootIn), false);
    }

    const auto& choices = controller_.cardChoices();
    if (!choices.empty()) {
        decor::shadowText(res(), FontRole::Heading, app::text::kChooseCard, Vector2{kCenterX, 240.0f}, theme::text);
    } else {
        // No card to pick (boss reward): a trophy medallion fills the stage instead of an empty screen.
        const float in = decor::easeOutBack(clock_.progress(0.4f, 0.6f));
        const Vector2 c{kCenterX, 404.0f};
        decor::glow(c, 250.0f + 14.0f * std::sin(clock_.time() * 2.0f), decor::alpha(theme::gold, 0.26f * in));
        for (int i = 0; i < 12; ++i) {
            const float angle = clock_.time() * 0.25f + static_cast<float>(i) * 0.5236f;
            DrawLineEx(Vector2{c.x + 112.0f * std::cos(angle), c.y + 112.0f * std::sin(angle)},
                       Vector2{c.x + 168.0f * std::cos(angle), c.y + 168.0f * std::sin(angle)}, 4.0f,
                       decor::alpha(theme::gold, 0.35f * in));
        }
        DrawCircleV(c, 100.0f * in, Color{14, 12, 20, 255});
        DrawCircleV(c, 92.0f * in, Color{70, 46, 22, 255});
        DrawRing(c, 92.0f * in, 100.0f * in, 0.0f, 360.0f, 64, theme::gold);
        decor::icon(res(), decor::Icon::Crown, c, 52.0f * in, Color{255, 226, 150, 255});
    }
    // Hovered card last so its zoom overlaps the neighbours.
    for (std::size_t pass = 0; pass < 2; ++pass) {
        for (std::size_t i = 0; i < choices.size(); ++i) {
            const bool raised = hover_[i] > 0.5f;
            if ((pass == 0) == raised) {
                continue;
            }
            const float in = decor::easeOutBack(dealt(i));
            if (dealt(i) <= 0.0f) {
                continue;
            }
            const bool chosen = controller_.chosen() == i;
            app::Rect rect = decor::scaled(choiceRect(i), 1.0f + 0.09f * hover_[i]);
            rect.y += (1.0f - in) * 420.0f - (chosen ? 14.0f : 0.0f);
            if (chosen) {
                decor::glow(Vector2{rect.x + rect.width / 2.0f, rect.y + rect.height / 2.0f}, rect.width * 0.95f,
                            decor::alpha(theme::gold, 0.35f + 0.1f * std::sin(clock_.time() * 4.0f)));
            }
            CardWidget card(*choices[i], rect);
            card.setHighlighted(chosen);
            app::InputSnapshot hover;
            hover.mouse = mouse_;
            card.handle(hover);
            card.draw(res());
        }
    }
    if (!choices.empty()) {
        const std::string choiceText = controller_.chosen()
                                           ? "Đã chọn: " + choices[*controller_.chosen()]->title()
                                           : std::string("Chưa chọn thẻ — bấm Tiếp tục sẽ bỏ qua thẻ thưởng");
        decor::shadowText(res(), FontRole::Small, choiceText, Vector2{kCenterX, 584.0f},
                          controller_.chosen() ? theme::good : theme::textDim);
        skip_.draw(res());
    }
    confirm_.draw(res());
}

void ResultScene::drawSummary() const {
    const core::RunSummary& summary = controller_.summary();
    const bool won = summary.won();
    decor::backdrop(won ? decor::Mood::Victory : decor::Mood::Defeat, clock_.time());
    const float titleIn = decor::easeOutBack(clock_.progress(0.0f, 0.5f));
    decor::titleText(res(), FontRole::Title, won ? app::text::kRunWon : app::text::kDefeat,
                     Vector2{kCenterX, 72.0f - (1.0f - titleIn) * 30.0f},
                     won ? Color{255, 220, 130, 255} : Color{240, 110, 100, 255},
                     won ? Color{255, 150, 40, 255} : Color{200, 30, 40, 255});
    decor::divider(Vector2{kCenterX, 116.0f}, 240.0f, decor::alpha(won ? theme::gold : theme::bad, 0.8f));

    const app::Rect stats{110.0f, 140.0f, 470.0f, 460.0f};
    decor::framedPanel(stats, won ? theme::gold : Color{170, 80, 80, 255});
    const auto row = [&](int index, decor::Icon icon, Color tint, const char* label, int value) {
        const float delay = 0.35f + 0.18f * static_cast<float>(index);
        const float in = decor::easeOutCubic(clock_.progress(delay, 0.3f));
        const float y = stats.y + 44.0f + 66.0f * static_cast<float>(index);
        const Vector2 medal{stats.x + 54.0f - (1.0f - in) * 20.0f, y + 14.0f};
        DrawCircleV(medal, 24.0f, decor::alpha(Color{10, 10, 18, 255}, in));
        DrawRing(medal, 22.0f, 24.0f, 0.0f, 360.0f, 28, decor::alpha(tint, in));
        decor::icon(res(), icon, medal, 12.0f, decor::alpha(tint, in));
        draw::text(res(), FontRole::Body, label, Vector2{stats.x + 96.0f, y + 2.0f}, decor::alpha(theme::text, in));
        const std::string number = std::to_string(counted(value, clock_.progress(delay, 0.9f)));
        decor::shadowTextAt(res(), FontRole::Heading, number,
                            Vector2{stats.x + stats.width - 44.0f - draw::measure(res(), FontRole::Heading, number).x, y - 2.0f},
                            decor::alpha(theme::text, in));
    };
    row(0, decor::Icon::Stairs, Color{170, 190, 240, 255}, app::text::kFloorsCleared, summary.floorsCleared());
    row(1, decor::Icon::Swords, Color{230, 130, 110, 255}, app::text::kEnemiesKilled, summary.enemiesKilled());
    row(2, decor::Icon::Skull, Color{210, 130, 220, 255}, app::text::kElitesKilled, summary.elitesKilled());

    // Illustration beside the score: the run's journal after a victory, the stage medallion of the tower after a
    // defeat. Without the picture the score stays centred in the panel.
    const float scoreIn = decor::easeOutCubic(clock_.progress(1.0f, 0.4f));
    decor::divider(Vector2{stats.x + stats.width / 2.0f, stats.y + 256.0f}, 170.0f, decor::alpha(theme::gold, 0.6f * scoreIn));
    float scoreX = stats.x + stats.width / 2.0f;
    if (const Texture2D* picture = res().art(won ? art::kJournal : art::kStageMedallion)) {
        const float pictureIn = decor::easeOutCubic(clock_.progress(0.8f, 0.6f));
        draw::picture(*picture, Vector2{stats.x + 118.0f, stats.y + 353.0f + (1.0f - pictureIn) * 12.0f}, 178.0f,
                      Fade(WHITE, pictureIn));
        scoreX = stats.x + 338.0f;
    }
    decor::shadowText(res(), FontRole::Heading, app::text::kScore, Vector2{scoreX, stats.y + 300.0f},
                      decor::alpha(theme::gold, scoreIn));
    decor::titleText(res(), FontRole::Title, std::to_string(counted(summary.score(), clock_.progress(1.0f, 1.2f))),
                     Vector2{scoreX, stats.y + 370.0f}, decor::alpha(Color{255, 226, 150, 255}, scoreIn),
                     Color{255, 160, 50, 255});

    const app::Rect deck{610.0f, 140.0f, 560.0f, 460.0f};
    decor::framedPanel(deck, Color{130, 140, 190, 255});
    const auto& titles = summary.deckTitles();
    decor::icon(res(), decor::Icon::Card, Vector2{deck.x + 44.0f, deck.y + 40.0f}, 13.0f, Color{170, 190, 240, 255});
    decor::shadowTextAt(res(), FontRole::Heading, std::string(app::text::kDeck) + " (" + std::to_string(titles.size()) + ")",
                        Vector2{deck.x + 72.0f, deck.y + 24.0f}, theme::text);
    const std::size_t capacity = kDeckColumns * kDeckRows;
    const std::size_t shown = titles.size() > capacity ? capacity - 1 : titles.size();
    const float chipWidth = (deck.width - 48.0f) / static_cast<float>(kDeckColumns);
    for (std::size_t i = 0; i <= shown && i < capacity; ++i) {
        const bool overflow = i == shown;
        if (overflow && titles.size() <= capacity) {
            break;
        }
        const float in = clock_.progress(0.5f + 0.03f * static_cast<float>(i), 0.25f);
        const app::Rect chip{deck.x + 24.0f + static_cast<float>(i % kDeckColumns) * chipWidth,
                             deck.y + 76.0f + static_cast<float>(i / kDeckColumns) * 33.0f, chipWidth - 8.0f, 28.0f};
        const std::string label = overflow ? "+" + std::to_string(titles.size() - shown) + " thẻ nữa" : titles[i];
        const bool upgraded = !overflow && !label.empty() && label.back() == '+';
        decor::plaque(chip, decor::alpha(Color{14, 14, 24, 230}, in),
                      decor::alpha(upgraded ? theme::good : Color{92, 96, 140, 255}, 0.8f * in));
        draw::textInBox(res(), FontRole::Small, label, chip,
                        decor::alpha(upgraded ? Color{180, 255, 170, 255} : theme::text, in));
    }
    menu_.draw(res());
}

}  // namespace game::ui
