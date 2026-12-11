#include "scenes/MapScene.h"

#include "Draw.h"
#include "scenes/RunStatusBar.h"

#include <game/app/UiText.h>

#include <cmath>
#include <string>

namespace game::ui {

namespace {

constexpr float kNodeRadius = 36.0f;

Color nodeColor(core::NodeType type) {
    switch (type) {
        case core::NodeType::NormalCombat:
            return Color{150, 70, 60, 255};
        case core::NodeType::EliteCombat:
            return Color{170, 40, 90, 255};
        case core::NodeType::Boss:
            return Color{120, 20, 30, 255};
        case core::NodeType::RestSite:
            return Color{200, 120, 40, 255};
        case core::NodeType::Shop:
            return Color{60, 130, 90, 255};
        case core::NodeType::EventTreasure:
            return Color{70, 100, 170, 255};
    }
    return theme::button;
}

// Small vector icon per node kind (no emoji glyphs in the font).
void drawNodeIcon(core::NodeType type, Vector2 c, Color ink) {
    switch (type) {
        case core::NodeType::NormalCombat:
        case core::NodeType::EliteCombat:
            DrawLineEx(Vector2{c.x - 14, c.y + 14}, Vector2{c.x + 14, c.y - 14}, 4.0f, ink);
            DrawLineEx(Vector2{c.x - 14, c.y - 14}, Vector2{c.x + 14, c.y + 14}, 4.0f, ink);
            DrawLineEx(Vector2{c.x - 16, c.y + 6}, Vector2{c.x - 6, c.y + 16}, 3.0f, ink);
            DrawLineEx(Vector2{c.x + 16, c.y + 6}, Vector2{c.x + 6, c.y + 16}, 3.0f, ink);
            if (type == core::NodeType::EliteCombat) {
                DrawTriangle(Vector2{c.x - 20, c.y - 22}, Vector2{c.x - 12, c.y - 14}, Vector2{c.x - 8, c.y - 24}, ink);
                DrawTriangle(Vector2{c.x + 20, c.y - 22}, Vector2{c.x + 8, c.y - 24}, Vector2{c.x + 12, c.y - 14}, ink);
            }
            return;
        case core::NodeType::Boss:
            DrawRectangleV(Vector2{c.x - 16, c.y + 2}, Vector2{32, 10}, ink);
            DrawTriangle(Vector2{c.x - 16, c.y + 2}, Vector2{c.x - 8, c.y + 2}, Vector2{c.x - 16, c.y - 14}, ink);
            DrawTriangle(Vector2{c.x - 6, c.y + 2}, Vector2{c.x + 6, c.y + 2}, Vector2{c.x, c.y - 18}, ink);
            DrawTriangle(Vector2{c.x + 8, c.y + 2}, Vector2{c.x + 16, c.y + 2}, Vector2{c.x + 16, c.y - 14}, ink);
            return;
        case core::NodeType::RestSite:
            DrawTriangle(Vector2{c.x - 12, c.y + 10}, Vector2{c.x + 12, c.y + 10}, Vector2{c.x, c.y - 18}, ink);
            DrawLineEx(Vector2{c.x - 16, c.y + 16}, Vector2{c.x + 16, c.y + 10}, 4.0f, Color{110, 70, 40, 255});
            DrawLineEx(Vector2{c.x - 16, c.y + 10}, Vector2{c.x + 16, c.y + 16}, 4.0f, Color{110, 70, 40, 255});
            return;
        case core::NodeType::Shop:
            DrawCircleV(Vector2{c.x, c.y + 4}, 14.0f, ink);
            DrawRectangleV(Vector2{c.x - 6, c.y - 16}, Vector2{12, 8}, ink);
            return;
        case core::NodeType::EventTreasure:
            DrawRectangleV(Vector2{c.x - 16, c.y - 8}, Vector2{32, 20}, ink);
            DrawRectangleV(Vector2{c.x - 16, c.y - 14}, Vector2{32, 6}, ink);
            DrawRectangleV(Vector2{c.x - 3, c.y - 6}, Vector2{6, 8}, Color{40, 40, 60, 255});
            return;
    }
}

void drawCheck(Vector2 c) {
    DrawLineEx(Vector2{c.x + 14, c.y - 30}, Vector2{c.x + 22, c.y - 22}, 5.0f, theme::good);
    DrawLineEx(Vector2{c.x + 22, c.y - 22}, Vector2{c.x + 38, c.y - 42}, 5.0f, theme::good);
}

}  // namespace

MapScene::MapScene(app::SceneNavigator& nav, const SceneContext& ctx)
    : UiScene(nav, ctx.res),
      controller_(ctx.run, nav),
      deck_(app::text::kViewDeck, app::Rect{app::kScreenWidth - 420.0f, 640.0f, 190.0f, 52.0f}),
      pause_(app::text::kPause, app::Rect{app::kScreenWidth - 214.0f, 640.0f, 190.0f, 52.0f}) {}

void MapScene::refresh() {
    nodes_ = controller_.nodes();
    if (const auto failure = controller_.takeSaveFailure()) {
        toast_.show(*failure, theme::bad);
    }
}

void MapScene::onEnter() { refresh(); }

void MapScene::onResume() { refresh(); }

Vector2 MapScene::nodeCenter(std::size_t index, std::size_t count) {
    const float span = app::kScreenWidth - 200.0f;
    const float step = count > 1 ? span / static_cast<float>(count - 1) : 0.0f;
    const float x = 100.0f + step * static_cast<float>(index);
    const float y = 360.0f + (index % 2 == 0 ? 70.0f : -70.0f);
    return Vector2{x, y};
}

std::optional<std::size_t> MapScene::nodeAt(app::Vec2 point) const {
    for (std::size_t i = 0; i < nodes_.size(); ++i) {
        const Vector2 c = nodeCenter(i, nodes_.size());
        if (CheckCollisionPointCircle(Vector2{point.x, point.y}, c, kNodeRadius)) {
            return i;
        }
    }
    return std::nullopt;
}

void MapScene::handleInput(const app::InputSnapshot& input) {
    hovered_ = nodeAt(input.mouse);
    if (input.escPressed) {
        controller_.openPause();
        return;
    }
    if (clicked(deck_, input)) {
        controller_.openDeck();
        return;
    }
    if (clicked(pause_, input)) {
        controller_.openPause();
        return;
    }
    if (input.leftPressed && hovered_) {
        const core::EnterResult result = controller_.select(nodes_[*hovered_].stageIndex);
        if (result == core::EnterResult::Ok) {
            res().play(Sfx::Click);
        } else {
            res().play(Sfx::Error);
            toast_.show(app::text::of(result), theme::bad);
        }
    }
}

void MapScene::update(float dtSeconds) {
    time_ += dtSeconds;
    toast_.update(dtSeconds);
}

void MapScene::draw() const {
    draw::backgroundGradient();
    drawRunStatusBar(res(), controller_.session());
    draw::textCentered(res(), FontRole::Heading, app::text::kMap, Vector2{app::kScreenWidth / 2.0f, 96.0f},
                       theme::gold);

    const std::size_t count = nodes_.size();
    for (std::size_t i = 0; i + 1 < count; ++i) {
        const bool done = nodes_[i].state == core::NodeState::Completed;
        DrawLineEx(nodeCenter(i, count), nodeCenter(i + 1, count), done ? 6.0f : 4.0f,
                   done ? Fade(theme::good, 0.7f) : Color{80, 80, 100, 255});
    }

    for (std::size_t i = 0; i < count; ++i) {
        const auto& node = nodes_[i];
        const Vector2 c = nodeCenter(i, count);
        const bool locked = node.state == core::NodeState::Locked;
        const bool current = node.state == core::NodeState::Available;
        if (current) {
            const float pulse = 0.5f + 0.5f * std::sin(time_ * 4.0f);
            DrawCircleV(c, kNodeRadius + 10.0f + 4.0f * pulse, Fade(theme::gold, 0.25f + 0.25f * pulse));
        }
        const Color fill = locked ? Color{60, 60, 72, 255} : nodeColor(node.type);
        DrawCircleV(c, kNodeRadius, fill);
        DrawRing(c, kNodeRadius - 3.0f, kNodeRadius, 0.0f, 360.0f, 48,
                 current ? theme::gold : (hovered_ == i ? theme::text : Color{0, 0, 0, 160}));
        drawNodeIcon(node.type, c, locked ? Color{120, 120, 130, 255} : theme::text);
        if (node.state == core::NodeState::Completed) {
            DrawCircleV(c, kNodeRadius, Color{0, 0, 0, 90});
            drawCheck(c);
        }
        const bool below = i % 2 == 0;
        const float labelY = below ? c.y + kNodeRadius + 8.0f : c.y - kNodeRadius - 58.0f;
        const Color labelColor = locked ? theme::textDim : theme::text;
        draw::textCentered(res(), FontRole::Small, std::to_string(node.stageIndex) + ". " + node.typeLabel,
                           Vector2{c.x, labelY + 10.0f}, current ? theme::gold : labelColor);
        draw::wrapped(res(), FontRole::Small, node.title, app::Rect{c.x - 62.0f, labelY + 24.0f, 124.0f, 40.0f},
                      labelColor, true);
    }

    // Legend + help.
    draw::text(res(), FontRole::Small, "Vàng nhấp nháy: tầng hiện tại  •  Dấu tích: đã hoàn thành  •  Xám: chưa mở",
               Vector2{24.0f, 656.0f}, theme::textDim);
    deck_.draw(res());
    pause_.draw(res());
    toast_.draw(res(), 600.0f);
}

}  // namespace game::ui
