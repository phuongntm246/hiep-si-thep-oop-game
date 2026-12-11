#include "scenes/ResultScene.h"

#include "Draw.h"
#include "widgets/CardWidget.h"

#include <game/app/UiText.h>
#include <game/core/Card.h>
#include <game/core/run/RewardService.h>
#include <game/core/run/ScoreCalculator.h>

#include <string>

namespace game::ui {

namespace {

constexpr float kChoiceWidth = 180.0f;
constexpr float kChoiceHeight = 250.0f;
constexpr float kChoiceGap = 40.0f;

}  // namespace

ResultScene::ResultScene(app::SceneNavigator& nav, const SceneContext& ctx)
    : UiScene(nav, ctx.res),
      controller_(ctx.services, ctx.run, nav),
      skip_(app::text::kSkipCard, app::Rect{app::kScreenWidth / 2.0f - 290.0f, 620.0f, 270.0f, 56.0f}),
      confirm_(app::text::kNext, app::Rect{app::kScreenWidth / 2.0f + 20.0f, 620.0f, 270.0f, 56.0f},
               ButtonStyle::Primary),
      menu_(app::text::kBackToMenu, app::Rect{app::kScreenWidth / 2.0f - 150.0f, 630.0f, 300.0f, 56.0f},
            ButtonStyle::Primary) {}

void ResultScene::onEnter() {
    if (controller_.mode() == app::RewardController::Mode::Summary) {
        res().play(controller_.summary().won() ? Sfx::Victory : Sfx::Defeat);
    } else if (controller_.cardChoices().empty()) {
        // The boss reward offers no card: no Skip button, so centre the single "Tiếp tục".
        confirm_.setBounds(app::Rect{app::kScreenWidth / 2.0f - 135.0f, 620.0f, 270.0f, 56.0f});
    }
}

app::Rect ResultScene::choiceRect(std::size_t index) const {
    const std::size_t count = controller_.cardChoices().size();
    const float total = static_cast<float>(count) * kChoiceWidth + static_cast<float>(count > 0 ? count - 1 : 0) * kChoiceGap;
    const float left = (app::kScreenWidth - total) / 2.0f;
    return app::Rect{left + static_cast<float>(index) * (kChoiceWidth + kChoiceGap), 330.0f, kChoiceWidth,
                     kChoiceHeight};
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

void ResultScene::update(float /*dtSeconds*/) {}

void ResultScene::draw() const {
    draw::backgroundGradient();
    if (controller_.mode() == app::RewardController::Mode::Reward) {
        drawReward();
    } else {
        drawSummary();
    }
}

void ResultScene::drawReward() const {
    const core::CombatReward& reward = controller_.reward();
    draw::textCentered(res(), FontRole::Title, app::text::kVictory, Vector2{app::kScreenWidth / 2.0f, 70.0f},
                       theme::gold);
    draw::panel(app::Rect{340.0f, 120.0f, 600.0f, 140.0f});
    draw::textCentered(res(), FontRole::Heading, app::text::kReward, Vector2{app::kScreenWidth / 2.0f, 148.0f},
                       theme::text);
    draw::textCentered(res(), FontRole::Body, "+" + std::to_string(reward.gold()) + " " + app::text::kGold,
                       Vector2{app::kScreenWidth / 2.0f, 192.0f}, theme::gold);
    if (const core::RelicDefinition* relic = controller_.relic()) {
        draw::textCentered(res(), FontRole::Body, std::string(app::text::kRelic) + ": " + relic->name(),
                           Vector2{app::kScreenWidth / 2.0f, 220.0f}, theme::accent);
        draw::textCentered(res(), FontRole::Small, relic->description(), Vector2{app::kScreenWidth / 2.0f, 244.0f},
                           theme::textDim);
    }

    const auto& choices = controller_.cardChoices();
    if (!choices.empty()) {
        draw::textCentered(res(), FontRole::Heading, app::text::kChooseCard,
                           Vector2{app::kScreenWidth / 2.0f, 300.0f}, theme::text);
    }
    for (std::size_t i = 0; i < choices.size(); ++i) {
        CardWidget card(*choices[i], choiceRect(i));
        card.setHighlighted(controller_.chosen() == i);
        app::InputSnapshot hover;
        hover.mouse = mouse_;
        card.handle(hover);
        card.draw(res());
    }
    if (!choices.empty()) {
        const std::string choiceText = controller_.chosen()
                                           ? "Đã chọn: " + choices[*controller_.chosen()]->title()
                                           : std::string("Chưa chọn thẻ — bấm Tiếp tục sẽ bỏ qua thẻ thưởng");
        draw::textCentered(res(), FontRole::Small, choiceText, Vector2{app::kScreenWidth / 2.0f, 600.0f},
                           controller_.chosen() ? theme::good : theme::textDim);
        skip_.draw(res());
    }
    confirm_.draw(res());
}

void ResultScene::drawSummary() const {
    const core::RunSummary& summary = controller_.summary();
    draw::textCentered(res(), FontRole::Title, summary.won() ? app::text::kRunWon : app::text::kDefeat,
                       Vector2{app::kScreenWidth / 2.0f, 80.0f}, summary.won() ? theme::gold : theme::bad);
    draw::panel(app::Rect{240.0f, 140.0f, 800.0f, 470.0f});

    const auto row = [&](float y, const char* label, int value) {
        draw::text(res(), FontRole::Body, label, Vector2{290.0f, y}, theme::textDim);
        draw::text(res(), FontRole::Body, std::to_string(value), Vector2{620.0f, y}, theme::text);
    };
    row(170.0f, app::text::kFloorsCleared, summary.floorsCleared());
    row(206.0f, app::text::kEnemiesKilled, summary.enemiesKilled());
    row(242.0f, app::text::kElitesKilled, summary.elitesKilled());
    draw::text(res(), FontRole::Heading, app::text::kScore, Vector2{290.0f, 282.0f}, theme::gold);
    draw::text(res(), FontRole::Heading, std::to_string(summary.score()), Vector2{620.0f, 282.0f}, theme::gold);

    draw::text(res(), FontRole::Body,
               std::string(app::text::kDeck) + " (" + std::to_string(summary.deckTitles().size()) + ")",
               Vector2{290.0f, 334.0f}, theme::text);
    const auto& titles = summary.deckTitles();
    for (std::size_t i = 0; i < titles.size(); ++i) {
        const float x = 290.0f + static_cast<float>(i / 10) * 180.0f;
        const float y = 368.0f + static_cast<float>(i % 10) * 23.0f;
        draw::text(res(), FontRole::Small, titles[i], Vector2{x, y}, theme::textDim);
    }
    menu_.draw(res());
}

}  // namespace game::ui
