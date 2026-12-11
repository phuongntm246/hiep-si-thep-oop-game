#include "scenes/RestSiteScene.h"

#include "Draw.h"
#include "scenes/RunStatusBar.h"
#include "widgets/CardWidget.h"

#include <game/app/UiText.h>
#include <game/core/Player.h>
#include <game/core/run/RunSession.h>

#include <algorithm>
#include <cmath>
#include <string>

namespace game::ui {

namespace {

using Step = app::RestSiteController::Step;

void drawCampfire(Vector2 c, float time) {
    for (int i = 0; i < 3; ++i) {
        const float fi = static_cast<float>(i);
        const float flicker = 8.0f * std::sin(time * (6.0f + fi) + fi);
        DrawTriangle(Vector2{c.x - 40 + fi * 10, c.y}, Vector2{c.x + 40 - fi * 10, c.y},
                     Vector2{c.x + flicker * 0.5f, c.y - 110 + fi * 28 + flicker},
                     i == 0 ? Color{220, 90, 30, 255} : (i == 1 ? Color{250, 160, 40, 255} : Color{255, 230, 120, 255}));
    }
    DrawLineEx(Vector2{c.x - 60, c.y + 14}, Vector2{c.x + 60, c.y - 4}, 12.0f, Color{100, 64, 36, 255});
    DrawLineEx(Vector2{c.x - 60, c.y - 4}, Vector2{c.x + 60, c.y + 14}, 12.0f, Color{120, 76, 44, 255});
    DrawCircleV(c, 140.0f, Fade(theme::energy, 0.06f + 0.02f * std::sin(time * 5.0f)));
}

}  // namespace

RestSiteScene::RestSiteScene(app::SceneNavigator& nav, const SceneContext& ctx)
    : UiScene(nav, ctx.res),
      controller_(ctx.services, ctx.run, nav),
      rest_(app::text::kRest, app::Rect{330.0f, 470.0f, 280.0f, 64.0f}, ButtonStyle::Primary),
      smith_(app::text::kSmith, app::Rect{670.0f, 470.0f, 280.0f, 64.0f}),
      cancel_(app::text::kCancel, app::Rect{app::kScreenWidth / 2.0f - 120.0f, 650.0f, 240.0f, 52.0f}),
      continue_(app::text::kNext, app::Rect{app::kScreenWidth / 2.0f - 140.0f, 560.0f, 280.0f, 60.0f},
                ButtonStyle::Primary),
      grid_(app::Rect{60.0f, 130.0f, 1160.0f, 510.0f}) {}

void RestSiteScene::onEnter() { refreshGrid(); }

void RestSiteScene::refreshGrid() {
    gridDeckIndices_ = controller_.upgradableIndices();
    std::vector<const core::Card*> cards;
    const core::Player& player = controller_.session().player();
    for (const std::size_t index : gridDeckIndices_) {
        cards.push_back(&player.cardAt(index));
    }
    grid_.setCards(std::move(cards));
    refreshPreview();
}

void RestSiteScene::refreshPreview() {
    const std::optional<std::size_t> hovered = grid_.hovered();
    if (hovered == previewFor_) return;
    previewFor_ = hovered;
    preview_ = hovered ? controller_.upgradePreview(gridDeckIndices_.at(*hovered)) : nullptr;
}

void RestSiteScene::drawPreview() const {
    const std::optional<app::Rect> cell = grid_.hoveredCell();
    if (!preview_ || !cell) return;
    constexpr float kWidth = 170.0f;
    constexpr float kHeight = 240.0f;
    float x = cell->x + cell->width + 18.0f;
    if (x + kWidth > app::kScreenWidth - 10.0f) x = cell->x - kWidth - 18.0f;
    const float y = std::clamp(cell->y - 30.0f, 120.0f, app::kScreenHeight - kHeight - 80.0f);
    draw::panel(app::Rect{x - 10.0f, y - 34.0f, kWidth + 20.0f, kHeight + 44.0f});
    draw::textCentered(res(), FontRole::Small, app::text::kUpgradePreview, Vector2{x + kWidth / 2.0f, y - 17.0f},
                       theme::good);
    CardWidget card(*preview_, app::Rect{x, y, kWidth, kHeight});
    card.setHighlighted(true);
    card.draw(res());
}

void RestSiteScene::handleInput(const app::InputSnapshot& input) {
    if (input.escPressed) {
        if (controller_.step() == Step::Smithing) {
            controller_.cancelSmith();
        } else {
            controller_.openPause();
        }
        return;
    }
    switch (controller_.step()) {
        case Step::Choosing:
            smith_.setEnabled(controller_.canSmith());
            if (clicked(rest_, input)) {
                if (controller_.rest() == core::RestResult::Ok) {
                    res().play(Sfx::Block);
                }
            } else if (clicked(smith_, input)) {
                controller_.beginSmith();
                refreshGrid();
            }
            return;
        case Step::Smithing:
            if (clicked(cancel_, input)) {
                controller_.cancelSmith();
                return;
            }
            grid_.handle(input);
            refreshPreview();
            if (const auto picked = grid_.takeClicked()) {
                if (controller_.smith(gridDeckIndices_.at(*picked)) == core::RestResult::Ok) {
                    res().play(Sfx::Buy);
                } else {
                    res().play(Sfx::Error);
                }
            }
            return;
        case Step::Done:
            if (clicked(continue_, input) || input.enterPressed) {
                controller_.continueToMap();
            }
            return;
    }
}

void RestSiteScene::update(float dtSeconds) { time_ += dtSeconds; }

void RestSiteScene::draw() const {
    draw::backgroundGradient();
    drawRunStatusBar(res(), controller_.session());
    const core::RunSession& session = controller_.session();
    switch (controller_.step()) {
        case Step::Choosing:
        case Step::Done: {
            draw::textCentered(res(), FontRole::Title, app::text::kRestSite, Vector2{app::kScreenWidth / 2.0f, 110.0f},
                               theme::energy);
            drawCampfire(Vector2{app::kScreenWidth / 2.0f, 330.0f}, time_);
            if (controller_.step() == Step::Choosing) {
                rest_.draw(res());
                smith_.draw(res());
                draw::textCentered(res(), FontRole::Small,
                                   "Hồi " + std::to_string(controller_.healAmount()) + " " + app::text::kHp,
                                   Vector2{470.0f, 552.0f}, theme::good);
                draw::textCentered(res(), FontRole::Small,
                                   controller_.canSmith() ? "Nâng cấp 1 thẻ trong bộ bài" : "Không còn thẻ để nâng cấp",
                                   Vector2{810.0f, 552.0f}, controller_.canSmith() ? theme::text : theme::textDim);
            } else {
                // Below the fire's glow (centre 330, radius 140) so the outcome never overlaps the campfire.
                draw::textCentered(res(), FontRole::Heading, controller_.outcome(),
                                   Vector2{app::kScreenWidth / 2.0f, 494.0f}, theme::good);
                draw::textCentered(res(), FontRole::Body,
                                   std::string(app::text::kHp) + ": " + std::to_string(session.currentHp()) + "/" +
                                       std::to_string(session.maxHp()) + "  —  Bấm Tiếp tục để lưu và về bản đồ",
                                   Vector2{app::kScreenWidth / 2.0f, 532.0f}, theme::text);
                continue_.draw(res());
            }
            break;
        }
        case Step::Smithing:
            draw::textCentered(res(), FontRole::Heading, app::text::kChooseUpgrade,
                               Vector2{app::kScreenWidth / 2.0f, 92.0f}, theme::gold);
            grid_.draw(res());
            cancel_.draw(res());
            drawPreview();
            break;
    }
    if (!controller_.message().empty()) {
        draw::textCentered(res(), FontRole::Body, controller_.message(), Vector2{app::kScreenWidth / 2.0f, 630.0f},
                           theme::bad);
    }
}

}  // namespace game::ui
