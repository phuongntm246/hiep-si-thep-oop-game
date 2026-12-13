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

constexpr float kCenterX = app::kScreenWidth / 2.0f;
constexpr Vector2 kFire{kCenterX, 468.0f};
constexpr app::Rect kRestCard{118.0f, 196.0f, 310.0f, 318.0f};
constexpr app::Rect kSmithCard{852.0f, 196.0f, 310.0f, 318.0f};
constexpr app::Rect kPreviewPanel{952.0f, 116.0f, 296.0f, 528.0f};

float flicker(float time, float seed) {
    return 0.5f * std::sin(time * (7.0f + seed) + seed * 3.1f) + 0.5f * std::sin(time * (11.3f + seed * 0.7f) + seed);
}

// One flame tongue: a round base tapering into a swaying tip.
void flame(Vector2 base, float width, float height, float sway, Color color) {
    DrawCircleV(Vector2{base.x, base.y - width * 0.5f}, width * 0.62f, color);
    DrawTriangle(Vector2{base.x - width * 0.6f, base.y - width * 0.6f}, Vector2{base.x + width * 0.6f, base.y - width * 0.6f},
                 Vector2{base.x + sway, base.y - height}, color);
}

void drawCampfire(Vector2 c, float time) {
    const float breath = 0.5f + 0.5f * flicker(time * 0.4f, 1.0f);
    decor::glow(Vector2{c.x, c.y - 40.0f}, 330.0f + 26.0f * breath, Color{255, 140, 50, 52});
    decor::glow(Vector2{c.x, c.y - 50.0f}, 150.0f + 14.0f * breath, Color{255, 190, 90, 70});
    DrawEllipse(static_cast<int>(c.x), static_cast<int>(c.y + 18.0f), 170.0f, 26.0f, Color{0, 0, 0, 110});
    DrawEllipse(static_cast<int>(c.x), static_cast<int>(c.y + 14.0f), 120.0f, 16.0f, Color{255, 150, 60, 46});
    // Ring of stones, then crossed logs.
    for (int i = 0; i < 9; ++i) {
        const float angle = static_cast<float>(i) * 0.698f;
        const Vector2 stone{c.x + 92.0f * std::cos(angle), c.y + 12.0f + 17.0f * std::sin(angle)};
        DrawEllipse(static_cast<int>(stone.x), static_cast<int>(stone.y), 17.0f, 11.0f, Color{58, 54, 62, 255});
        DrawEllipse(static_cast<int>(stone.x - 3.0f), static_cast<int>(stone.y - 3.0f), 9.0f, 4.0f, Color{96, 86, 88, 255});
    }
    DrawLineEx(Vector2{c.x - 72.0f, c.y + 12.0f}, Vector2{c.x + 70.0f, c.y - 12.0f}, 17.0f, Color{74, 44, 26, 255});
    DrawLineEx(Vector2{c.x - 70.0f, c.y - 12.0f}, Vector2{c.x + 72.0f, c.y + 12.0f}, 17.0f, Color{98, 60, 34, 255});
    DrawLineEx(Vector2{c.x - 60.0f, c.y - 14.0f}, Vector2{c.x + 60.0f, c.y + 8.0f}, 4.0f, Color{150, 96, 52, 255});
    // Layered tongues: red outside, yellow core.
    const Color layers[3] = {Color{214, 70, 28, 235}, Color{250, 150, 40, 240}, Color{255, 232, 140, 245}};
    for (int layer = 0; layer < 3; ++layer) {
        const float shrink = 1.0f - 0.27f * static_cast<float>(layer);
        for (int i = -1; i <= 1; ++i) {
            const float seed = static_cast<float>(layer * 3 + i + 2);
            const float f = flicker(time, seed);
            const float offset = static_cast<float>(i) * 30.0f * shrink;
            flame(Vector2{c.x + offset, c.y + 4.0f}, 40.0f * shrink,
                  (i == 0 ? 150.0f : 104.0f) * shrink + 16.0f * f, 14.0f * flicker(time * 0.8f, seed + 5.0f), layers[layer]);
        }
    }
    // Sparks.
    for (int i = 0; i < 16; ++i) {
        const float fi = static_cast<float>(i);
        const float life = std::fmod(time * (0.35f + 0.05f * fi) + fi * 0.37f, 1.0f);
        const Vector2 p{c.x + 46.0f * std::sin(fi * 2.4f) + 22.0f * std::sin(time * 1.7f + fi) * life, c.y - 50.0f - 230.0f * life};
        DrawCircleV(p, 2.4f * (1.0f - life) + 0.6f, decor::alpha(Color{255, 200, 110, 255}, 1.0f - life));
    }
}

}  // namespace

RestSiteScene::RestSiteScene(app::SceneNavigator& nav, const SceneContext& ctx)
    : UiScene(nav, ctx.res),
      controller_(ctx.services, ctx.run, nav),
      catalog_(ctx.services.game.content()),
      rest_(ChoiceCard::Content{}, kRestCard),
      smith_(ChoiceCard::Content{}, kSmithCard),
      cancel_(app::text::kCancel, app::Rect{376.0f, 654.0f, 240.0f, 50.0f}),
      continue_(app::text::kNext, app::Rect{kCenterX - 140.0f, 628.0f, 280.0f, 58.0f}, ButtonStyle::Primary),
      grid_(app::Rect{36.0f, 128.0f, 900.0f, 516.0f}),
      clock_(&ctx.services.settings) {
    grid_.setHoverZoom(false);  // the side panel shows the hovered card before/after instead
}

void RestSiteScene::onEnter() {
    refreshChoices();
    refreshGrid();
}

void RestSiteScene::refreshChoices() {
    rest_.setContent(ChoiceCard::Content{decor::Icon::Heart, theme::good, app::text::kRest,
                                         "Ngồi bên đống lửa, băng bó vết thương và lấy lại sức.",
                                         "Hồi " + std::to_string(controller_.healAmount()) + " " + app::text::kHp, "", ""});
    smith_.setContent(ChoiceCard::Content{decor::Icon::Hammer, theme::energy, app::text::kSmith,
                                          "Nâng cấp 1 thẻ trong bộ bài lên phiên bản +.", "Chọn thẻ để nâng cấp",
                                          "Không còn thẻ để nâng cấp", ""});
    smith_.setEnabled(controller_.canSmith());
}

void RestSiteScene::refreshGrid() {
    gridDeckIndices_ = controller_.upgradableIndices();
    std::vector<const core::Card*> cards;
    const core::Player& player = controller_.session().player();
    for (const std::size_t index : gridDeckIndices_) {
        cards.push_back(&player.cardAt(index));
    }
    grid_.setCards(std::move(cards));
    previewFor_.reset();
    preview_.reset();
    refreshPreview();
}

void RestSiteScene::refreshPreview() {
    const std::optional<std::size_t> hovered = grid_.hovered();
    if (hovered == previewFor_) return;
    previewFor_ = hovered;
    preview_ = hovered ? controller_.upgradePreview(gridDeckIndices_.at(*hovered)) : nullptr;
}

void RestSiteScene::handleInput(const app::InputSnapshot& input) {
    mouse_ = input.mouse;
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
            if (rest_.handle(input)) {
                if (controller_.rest() == core::RestResult::Ok) {
                    res().play(Sfx::Block);
                } else {
                    res().play(Sfx::Error);
                }
            } else if (smith_.handle(input)) {
                res().play(Sfx::Click);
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

void RestSiteScene::update(float dtSeconds) {
    clock_.tick(dtSeconds);
    rest_.setReveal(clock_.progress(0.25f, 0.45f));
    smith_.setReveal(clock_.progress(0.37f, 0.45f));
    // Polymorphic sweep: each widget eases its own hover state.
    for (Widget* widget : {static_cast<Widget*>(&rest_), static_cast<Widget*>(&smith_), static_cast<Widget*>(&cancel_),
                           static_cast<Widget*>(&continue_), static_cast<Widget*>(&grid_)}) {
        widget->update(clock_.step());
    }
    if (controller_.step() == Step::Done && doneAt_ < 0.0f) {
        doneAt_ = clock_.time();
    }
}

void RestSiteScene::drawSmithing() const {
    draw::shadeScreen(Color{8, 8, 14, 250});  // nearly opaque: the campfire must not show through the cards
    decor::shadowText(res(), FontRole::Heading, app::text::kChooseUpgrade, Vector2{486.0f, 92.0f}, theme::gold);
    grid_.draw(res());
    cancel_.draw(res());

    decor::framedPanel(kPreviewPanel, theme::energy);
    const float cx = kPreviewPanel.x + kPreviewPanel.width / 2.0f;
    const std::optional<std::size_t> hovered = grid_.hovered();
    if (!preview_ || !hovered) {
        decor::icon(res(), decor::Icon::Hammer, Vector2{cx, kPreviewPanel.y + 210.0f}, 30.0f, decor::alpha(theme::energy, 0.5f));
        draw::wrapped(res(), FontRole::Small, "Di chuột lên một thẻ để xem trước bản nâng cấp",
                      app::Rect{kPreviewPanel.x + 30.0f, kPreviewPanel.y + 270.0f, kPreviewPanel.width - 60.0f, 80.0f},
                      theme::textDim, true);
        return;
    }
    constexpr float kWidth = 150.0f;
    constexpr float kHeight = 212.0f;
    const core::Card& before = controller_.session().player().cardAt(gridDeckIndices_.at(*hovered));
    draw::textCentered(res(), FontRole::Small, "Hiện tại", Vector2{cx, kPreviewPanel.y + 26.0f}, theme::textDim);
    CardWidget(before, app::Rect{cx - kWidth / 2.0f, kPreviewPanel.y + 42.0f, kWidth, kHeight}).draw(res());
    const float arrowY = kPreviewPanel.y + 268.0f + 3.0f * std::sin(clock_.time() * 5.0f);
    DrawTriangle(Vector2{cx - 12.0f, arrowY - 6.0f}, Vector2{cx, arrowY + 8.0f}, Vector2{cx + 12.0f, arrowY - 6.0f}, theme::good);
    draw::textCentered(res(), FontRole::Small, app::text::kUpgradePreview, Vector2{cx, kPreviewPanel.y + 290.0f}, theme::good);
    const app::Rect after{cx - kWidth / 2.0f, kPreviewPanel.y + 304.0f, kWidth, kHeight};
    decor::glow(Vector2{cx, after.y + kHeight / 2.0f}, 150.0f, decor::alpha(theme::good, 0.22f));
    CardWidget upgraded(*preview_, after);
    upgraded.setHighlighted(true);
    upgraded.draw(res());
}

void RestSiteScene::draw() const {
    decor::backdrop(decor::Mood::Rest, clock_.time());
    const core::RunSession& session = controller_.session();
    decor::titleText(res(), FontRole::Title, app::text::kRestSite, Vector2{kCenterX, 110.0f}, Color{255, 200, 120, 255},
                     Color{255, 120, 40, 255});
    drawCampfire(kFire, clock_.time());
    switch (controller_.step()) {
        case Step::Choosing:
            decor::shadowText(res(), FontRole::Body, "Chọn một hành động", Vector2{kCenterX, 158.0f}, theme::textDim);
            rest_.draw(res());
            smith_.draw(res());
            break;
        case Step::Done: {
            const float in = decor::easeOutBack(decor::clamp01((clock_.time() - std::max(0.0f, doneAt_)) / 0.4f));
            const app::Rect box{kCenterX - 290.0f, 508.0f + (1.0f - in) * 30.0f, 580.0f, 96.0f};
            decor::framedPanel(box, theme::good);
            decor::shadowText(res(), FontRole::Heading, controller_.outcome(), Vector2{kCenterX, box.y + 32.0f}, theme::good);
            draw::textCentered(res(), FontRole::Small,
                               std::string(app::text::kHp) + ": " + std::to_string(session.currentHp()) + "/" +
                                   std::to_string(session.maxHp()) + "  —  Bấm Tiếp tục để lưu và về bản đồ",
                               Vector2{kCenterX, box.y + 68.0f}, theme::text);
            continue_.draw(res());
            break;
        }
        case Step::Smithing:
            drawSmithing();
            break;
    }
    if (!controller_.message().empty()) {
        const Vector2 size = draw::measure(res(), FontRole::Body, controller_.message());
        const app::Rect tag{kCenterX - size.x / 2.0f - 24.0f, 520.0f, size.x + 48.0f, 40.0f};
        decor::plaque(tag, Color{24, 14, 18, 235}, theme::bad);
        draw::textInBox(res(), FontRole::Body, controller_.message(), tag, theme::bad);
    }
    drawRunStatusBar(res(), session, catalog_, mouse_);
    decor::sceneFade(clock_.progress(0.0f, 0.35f));
}

}  // namespace game::ui
