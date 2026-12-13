#include "scenes/EventScene.h"

#include "Draw.h"
#include "scenes/RunStatusBar.h"

#include <game/app/UiText.h>

#include <algorithm>
#include <cmath>

namespace game::ui {

namespace {

constexpr float kCenterX = app::kScreenWidth / 2.0f;
constexpr float kCardWidth = 320.0f;
constexpr float kCardHeight = 318.0f;
constexpr float kCardTop = 214.0f;

// Two options flank the chest; any other count is spread in one row.
app::Rect optionRect(std::size_t index, std::size_t count) {
    if (count == 2) {
        return app::Rect{index == 0 ? 84.0f : app::kScreenWidth - 84.0f - kCardWidth, kCardTop, kCardWidth, kCardHeight};
    }
    const float slot = app::kScreenWidth / static_cast<float>(std::max<std::size_t>(1, count));
    return app::Rect{slot * (static_cast<float>(index) + 0.5f) - kCardWidth / 2.0f, kCardTop + 90.0f, kCardWidth, kCardHeight};
}

void drawChest(const ResourceCache& res, Vector2 c, float open, float time) {
    const Color wood{124, 74, 38, 255};
    const Color woodDark{84, 48, 26, 255};
    const Color metal{226, 180, 72, 255};
    DrawEllipse(static_cast<int>(c.x), static_cast<int>(c.y + 62.0f), 150.0f, 20.0f, Color{0, 0, 0, 120});
    if (open > 0.0f) {
        // Light and coins pouring out of the open chest.
        decor::glow(Vector2{c.x, c.y - 50.0f}, 210.0f + 10.0f * std::sin(time * 4.0f), decor::alpha(Color{255, 214, 110, 255}, 0.4f * open));
        for (int i = 0; i < 7; ++i) {
            const float angle = -1.57f + (static_cast<float>(i) - 3.0f) * 0.22f + 0.04f * std::sin(time * 2.0f + static_cast<float>(i));
            DrawLineEx(Vector2{c.x, c.y - 30.0f}, Vector2{c.x + 240.0f * std::cos(angle), c.y - 30.0f + 240.0f * std::sin(angle)},
                       5.0f, decor::alpha(Color{255, 226, 140, 255}, 0.14f * open));
        }
        DrawRectangleV(Vector2{c.x - 100.0f, c.y - 74.0f}, Vector2{200.0f, 46.0f}, decor::alpha(Color{38, 20, 12, 255}, open));
        for (int i = 0; i < 9; ++i) {
            const float fi = static_cast<float>(i);
            decor::icon(res, decor::Icon::Coin, Vector2{c.x - 76.0f + fi * 19.0f, c.y - 34.0f - 8.0f * std::fabs(std::sin(fi * 1.9f))},
                        9.0f, decor::alpha(theme::gold, open));
        }
    }
    // Body.
    DrawRectangleRounded(Rectangle{c.x - 108.0f, c.y - 30.0f, 216.0f, 94.0f}, 0.14f, 6, woodDark);
    DrawRectangleRounded(Rectangle{c.x - 102.0f, c.y - 24.0f, 204.0f, 82.0f}, 0.12f, 6, wood);
    for (int i = -1; i <= 1; i += 2) {
        DrawRectangleV(Vector2{c.x + static_cast<float>(i) * 70.0f - 9.0f, c.y - 30.0f}, Vector2{18.0f, 94.0f}, metal);
    }
    DrawRectangleV(Vector2{c.x - 108.0f, c.y - 32.0f}, Vector2{216.0f, 10.0f}, metal);
    // Lid lifts and tilts back as the chest opens.
    const float lidY = c.y - 84.0f - 30.0f * open;
    const float lidHeight = 56.0f - 22.0f * open;
    DrawRectangleRounded(Rectangle{c.x - 112.0f, lidY, 224.0f, lidHeight}, 0.6f, 8, woodDark);
    DrawRectangleRounded(Rectangle{c.x - 106.0f, lidY + 5.0f, 212.0f, lidHeight - 10.0f}, 0.6f, 8, wood);
    for (int i = -1; i <= 1; i += 2) {
        DrawRectangleV(Vector2{c.x + static_cast<float>(i) * 70.0f - 9.0f, lidY + 2.0f}, Vector2{18.0f, lidHeight - 4.0f}, metal);
    }
    // Lock plate.
    DrawRectangleRounded(Rectangle{c.x - 17.0f, c.y - 40.0f, 34.0f, 40.0f}, 0.3f, 6, metal);
    DrawCircleV(Vector2{c.x, c.y - 24.0f}, 5.0f, woodDark);
    DrawRectangleV(Vector2{c.x - 2.0f, c.y - 24.0f}, Vector2{4.0f, 12.0f}, woodDark);
    if (open <= 0.0f) {
        const float twinkle = 0.5f + 0.5f * std::sin(time * 3.0f);
        decor::glow(Vector2{c.x, c.y - 20.0f}, 150.0f, decor::alpha(Color{255, 214, 110, 255}, 0.10f + 0.08f * twinkle));
    }
}

}  // namespace

EventScene::EventScene(app::SceneNavigator& nav, const SceneContext& ctx)
    : UiScene(nav, ctx.res),
      run_(ctx.run),
      catalog_(ctx.services.game.content()),
      controller_(ctx.services, ctx.run, nav),
      continue_(app::text::kNext, app::Rect{kCenterX - 140.0f, 626.0f, 280.0f, 58.0f}, ButtonStyle::Primary),
      clock_(&ctx.services.settings) {
    const std::vector<std::string> labels = controller_.optionLabels();
    const std::vector<std::string> descriptions = controller_.optionDescriptions();
    for (std::size_t i = 0; i < labels.size(); ++i) {
        // Cosmetic only: a label mentioning "Vàng" gets the coin medallion, anything else the painted relic (the
        // option names no relic id, so there is no specific icon to show).
        const bool gold = labels[i].find(app::text::kGold) != std::string::npos;
        options_.emplace_back(ChoiceCard::Content{gold ? decor::Icon::Coin : decor::Icon::Relic,
                                                  gold ? theme::gold : Color{190, 150, 250, 255}, labels[i],
                                                  i < descriptions.size() ? descriptions[i] : std::string(), "Nhấp để chọn",
                                                  "Đã bỏ qua", gold ? std::string() : std::string(art::kRelic)},
                              optionRect(i, labels.size()));
    }
}

void EventScene::handleInput(const app::InputSnapshot& input) {
    mouse_ = input.mouse;
    if (input.escPressed) {
        controller_.openPause();
        return;
    }
    if (controller_.decided()) {
        if (clicked(continue_, input) || input.enterPressed) {
            controller_.continueToMap();
        }
        return;
    }
    for (std::size_t i = 0; i < options_.size(); ++i) {
        if (options_[i].handle(input) && controller_.choose(i)) {
            res().play(Sfx::Buy);
            return;
        }
    }
}

void EventScene::update(float dtSeconds) {
    clock_.tick(dtSeconds);
    if (controller_.decided() && openedAt_ < 0.0f) {
        openedAt_ = clock_.time();
    }
    for (std::size_t i = 0; i < options_.size(); ++i) {
        const bool chosen = controller_.chosenIndex() == i;
        options_[i].setEnabled(!controller_.decided() || chosen);
        options_[i].setSelected(chosen);
        options_[i].setReveal(clock_.progress(0.3f + 0.14f * static_cast<float>(i), 0.45f));
        options_[i].update(clock_.step());
    }
    continue_.update(clock_.step());
}

void EventScene::draw() const {
    decor::backdrop(decor::Mood::Event, clock_.time());
    decor::shadowText(res(), FontRole::Small, app::text::kEvent, Vector2{kCenterX, 84.0f}, theme::textDim);
    decor::titleText(res(), FontRole::Title, controller_.title(), Vector2{kCenterX, 126.0f}, Color{255, 220, 130, 255},
                     Color{230, 150, 40, 255});
    const bool decided = controller_.decided();
    decor::shadowText(res(), FontRole::Body, decided ? "Phần thưởng đã về tay bạn" : "Chọn một phần thưởng",
                      Vector2{kCenterX, 174.0f}, decided ? theme::good : theme::text);
    const float open = decided ? decor::easeOutBack(decor::clamp01((clock_.time() - std::max(0.0f, openedAt_)) / 0.5f)) : 0.0f;
    drawChest(res(), Vector2{kCenterX, 420.0f}, open, clock_.time());
    for (const ChoiceCard& option : options_) {
        option.draw(res());
    }
    if (decided) {
        continue_.draw(res());
    }
    drawRunStatusBar(res(), run_.session(), catalog_, mouse_);
    decor::sceneFade(clock_.progress(0.0f, 0.35f));
}

}  // namespace game::ui
