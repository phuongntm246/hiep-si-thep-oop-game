#include "scenes/MapScene.h"

#include "Draw.h"
#include "scenes/RunStatusBar.h"

#include <game/app/UiText.h>

#include <algorithm>
#include <cmath>
#include <string>

namespace game::ui {

namespace {

constexpr float kPi = 3.14159265f;
constexpr app::Rect kBoard{24.0f, 70.0f, 1232.0f, 548.0f};
constexpr float kShakeSeconds = 0.45f;

float radiusOf(core::NodeType type) { return type == core::NodeType::Boss ? 44.0f : 34.0f; }

Color nodeColor(core::NodeType type) {
    switch (type) {
        case core::NodeType::NormalCombat:
            return Color{158, 72, 58, 255};
        case core::NodeType::EliteCombat:
            return Color{150, 44, 110, 255};
        case core::NodeType::Boss:
            return Color{150, 24, 34, 255};
        case core::NodeType::RestSite:
            return Color{206, 122, 40, 255};
        case core::NodeType::Shop:
            return Color{52, 138, 110, 255};
        case core::NodeType::EventTreasure:
            return Color{64, 104, 184, 255};
    }
    return theme::button;
}

decor::Icon nodeIcon(core::NodeType type) {
    switch (type) {
        case core::NodeType::NormalCombat:
            return decor::Icon::Swords;
        case core::NodeType::EliteCombat:
            return decor::Icon::Skull;
        case core::NodeType::Boss:
            return decor::Icon::Crown;
        case core::NodeType::RestSite:
            return decor::Icon::Flame;
        case core::NodeType::Shop:
            return decor::Icon::Bag;
        case core::NodeType::EventTreasure:
            return decor::Icon::Chest;
    }
    return decor::Icon::Swords;
}

const char* stateLine(core::NodeState state) {
    switch (state) {
        case core::NodeState::Completed:
            return "Đã hoàn thành";
        case core::NodeState::Available:
            return "Đang mở — nhấp để vào";
        case core::NodeState::Locked:
            return "Chưa mở khóa";
    }
    return "";
}

float noise(int n) {
    const float s = std::sin(static_cast<float>(n) * 91.7f + 47.3f) * 43758.547f;
    return s - std::floor(s);
}

}  // namespace

MapScene::MapScene(app::SceneNavigator& nav, const SceneContext& ctx)
    : UiScene(nav, ctx.res),
      controller_(ctx.run, nav),
      catalog_(ctx.services.game.content()),
      deck_(app::text::kViewDeck, app::Rect{app::kScreenWidth - 428.0f, 642.0f, 196.0f, 52.0f}),
      pause_(app::text::kPause, app::Rect{app::kScreenWidth - 220.0f, 642.0f, 196.0f, 52.0f}),
      clock_(&ctx.services.settings) {}

void MapScene::refresh() {
    nodes_ = controller_.nodes();
    if (const auto failure = controller_.takeSaveFailure()) {
        toast_.show(*failure, theme::bad, 3.0f);
    }
}

void MapScene::onEnter() { refresh(); }

void MapScene::onResume() { refresh(); }

Vector2 MapScene::pathPoint(float position) const {
    const float last = nodes_.size() > 1 ? static_cast<float>(nodes_.size() - 1) : 1.0f;
    const float u = position / last;
    return Vector2{130.0f + 1020.0f * u,
                   392.0f + 150.0f * std::sin(u * 3.0f * kPi + kPi) * (1.0f - 0.2f * u) - 44.0f * u};
}

Vector2 MapScene::nodeCenter(std::size_t index) const { return pathPoint(static_cast<float>(index)); }

std::optional<std::size_t> MapScene::nodeAt(app::Vec2 point) const {
    for (std::size_t i = 0; i < nodes_.size(); ++i) {
        if (CheckCollisionPointCircle(draw::rl(point), nodeCenter(i), radiusOf(nodes_[i].type) + 4.0f)) {
            return i;
        }
    }
    return std::nullopt;
}

float MapScene::reached() const {
    for (std::size_t i = 0; i < nodes_.size(); ++i) {
        if (nodes_[i].state != core::NodeState::Completed) {
            return static_cast<float>(i);
        }
    }
    return nodes_.empty() ? 0.0f : static_cast<float>(nodes_.size() - 1);
}

void MapScene::handleInput(const app::InputSnapshot& input) {
    mouse_ = input.mouse;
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
            rejected_ = hovered_;
            rejectTime_ = kShakeSeconds;
            toast_.show(app::text::of(result), theme::bad, 2.0f, true);
        }
    }
}

void MapScene::update(float dtSeconds) {
    clock_.tick(dtSeconds);
    toast_.update(dtSeconds);
    rejectTime_ = std::max(0.0f, rejectTime_ - clock_.step());
    deck_.update(clock_.step());
    pause_.update(clock_.step());
}

void MapScene::drawBoard() const {
    decor::framedPanel(kBoard, Color{150, 126, 80, 255});
    // Faint terrain marks so the board reads as a map, not an empty panel.
    for (int i = 0; i < 46; ++i) {
        const float x = kBoard.x + 40.0f + noise(i * 3) * (kBoard.width - 80.0f);
        const float y = kBoard.y + 70.0f + noise(i * 7 + 1) * (kBoard.height - 110.0f);
        const float s = 7.0f + 9.0f * noise(i * 5 + 2);
        const Color ink{120, 130, 170, static_cast<unsigned char>(18 + static_cast<int>(22.0f * noise(i)))};
        if (i % 3 == 0) {
            DrawTriangle(Vector2{x, y - s}, Vector2{x - s, y + s * 0.6f}, Vector2{x + s, y + s * 0.6f}, ink);
            DrawTriangle(Vector2{x + s * 0.9f, y - s * 0.4f}, Vector2{x + s * 0.2f, y + s * 0.6f},
                         Vector2{x + s * 1.6f, y + s * 0.6f}, ink);
        } else if (i % 3 == 1) {
            DrawCircleV(Vector2{x, y}, s * 0.5f, ink);
            DrawRectangleV(Vector2{x - 1.0f, y}, Vector2{2.0f, s}, ink);
        } else {
            DrawLineEx(Vector2{x - s, y}, Vector2{x - s * 0.3f, y - 3.0f}, 2.0f, ink);
            DrawLineEx(Vector2{x - s * 0.3f, y - 3.0f}, Vector2{x + s * 0.4f, y}, 2.0f, ink);
            DrawLineEx(Vector2{x + s * 0.4f, y}, Vector2{x + s, y - 3.0f}, 2.0f, ink);
        }
    }
    decor::shadowText(res(), FontRole::Heading, app::text::kMap, Vector2{app::kScreenWidth / 2.0f, 104.0f}, theme::gold);
    decor::divider(Vector2{app::kScreenWidth / 2.0f, 126.0f}, 170.0f, decor::alpha(theme::gold, 0.7f));
}

void MapScene::drawPath() const {
    if (nodes_.size() < 2) {
        return;
    }
    const float end = static_cast<float>(nodes_.size() - 1);
    // The lit part of the road grows from the previous node to the open one as the map appears.
    const float goal = reached();
    const float lit = std::max(0.0f, goal - 1.0f + decor::easeOutCubic(clock_.progress(0.25f, 0.9f)));
    constexpr float kStep = 0.04f;
    int segment = 0;
    for (float s = 0.0f; s < end - 0.001f; s += kStep, ++segment) {
        const Vector2 a = pathPoint(s);
        const Vector2 b = pathPoint(std::min(end, s + kStep));
        if (s + kStep <= std::min(lit, goal) + 0.001f) {
            DrawLineEx(a, b, 10.0f, Color{60, 40, 14, 200});
            DrawLineEx(a, b, 5.0f, Color{240, 196, 80, 255});
        } else if (segment % 3 != 2) {
            DrawLineEx(a, b, 4.0f, Color{96, 100, 132, 190});
        }
    }
}

void MapScene::drawNode(std::size_t index) const {
    const auto& node = nodes_[index];
    Vector2 c = nodeCenter(index);
    const float radius = radiusOf(node.type);
    const bool locked = node.state == core::NodeState::Locked;
    const bool current = node.state == core::NodeState::Available;
    const bool done = node.state == core::NodeState::Completed;
    const bool hover = hovered_ == index;
    const float time = clock_.time();
    const float appear = decor::easeOutBack(clock_.progress(0.05f + 0.04f * static_cast<float>(index), 0.35f));
    if (rejected_ == index && rejectTime_ > 0.0f) {
        c.x += 7.0f * std::sin(rejectTime_ * 60.0f) * (rejectTime_ / kShakeSeconds);
    }
    const float r = radius * (0.6f + 0.4f * appear) * (hover && !locked ? 1.06f : 1.0f);

    if (current) {
        // Beacon: light column, expanding rings and a bobbing marker.
        const float pulse = 0.5f + 0.5f * std::sin(time * 3.2f);
        DrawRectangleGradientV(static_cast<int>(c.x - 16.0f), static_cast<int>(c.y - 190.0f), 32, 190,
                               Color{255, 210, 110, 0}, Color{255, 210, 110, 70});
        decor::glow(c, r + 50.0f + 8.0f * pulse, Color{255, 200, 90, 90});
        for (int ring = 0; ring < 2; ++ring) {
            const float phase = std::fmod(time * 0.7f + 0.5f * static_cast<float>(ring), 1.0f);
            DrawRing(c, r + 6.0f + 30.0f * phase, r + 9.0f + 30.0f * phase, 0.0f, 360.0f, 48,
                     decor::alpha(theme::gold, 0.7f * (1.0f - phase)));
        }
        const float bob = c.y - r - 26.0f - 6.0f * pulse;
        DrawTriangle(Vector2{c.x - 11.0f, bob - 14.0f}, Vector2{c.x, bob}, Vector2{c.x + 11.0f, bob - 14.0f}, theme::gold);
    }

    const Color base = nodeColor(node.type);
    const Color fill = locked ? Color{52, 54, 68, 255} : (done ? decor::mix(base, Color{40, 42, 54, 255}, 0.55f) : base);
    DrawCircleV(Vector2{c.x + 2.0f, c.y + 6.0f}, r + 5.0f, Color{0, 0, 0, 120});
    DrawCircleV(c, r + 5.0f, Color{20, 20, 30, 255});
    DrawCircleV(c, r, fill);
    DrawCircleGradient(Vector2{c.x - r * 0.3f, c.y - r * 0.35f}, r * 0.9f, Color{255, 255, 255, static_cast<unsigned char>(locked ? 14 : 46)},
                       Color{255, 255, 255, 0});
    const Color rim = current ? theme::gold : (hover ? theme::text : (locked ? Color{84, 86, 104, 255} : Color{196, 170, 110, 255}));
    DrawRing(c, r + 1.0f, r + 5.0f, 0.0f, 360.0f, 48, rim);
    decor::icon(res(), nodeIcon(node.type), c, r * 0.52f, locked ? Color{120, 122, 138, 255} : Color{250, 240, 216, 255});

    const Vector2 badge{c.x + r * 0.74f, c.y + r * 0.74f};
    if (done) {
        DrawCircleV(c, r, Color{0, 0, 0, 70});
        DrawCircleV(badge, 13.0f, Color{16, 40, 24, 255});
        DrawRing(badge, 11.5f, 13.0f, 0.0f, 360.0f, 24, theme::good);
        decor::icon(res(), decor::Icon::Check, badge, 7.0f, theme::good);
    } else if (locked) {
        DrawCircleV(badge, 12.0f, Color{16, 16, 24, 255});
        decor::icon(res(), decor::Icon::Lock, Vector2{badge.x, badge.y + 1.0f}, 6.5f, Color{140, 142, 160, 255});
    }

    const Color labelColor = current ? theme::gold : (locked ? theme::textDim : theme::text);
    decor::shadowText(res(), FontRole::Small, std::to_string(node.stageIndex) + ". " + node.typeLabel,
                      Vector2{c.x, c.y + radius + 22.0f}, labelColor);
}

void MapScene::drawDestination() const {
    const app::Rect box{24.0f, 632.0f, 780.0f, 70.0f};
    decor::framedPanel(box, Color{120, 110, 90, 255});
    const auto next = std::find_if(nodes_.begin(), nodes_.end(),
                                   [](const auto& node) { return node.state == core::NodeState::Available; });
    if (next == nodes_.end()) {
        draw::text(res(), FontRole::Body, "Hành trình đã kết thúc", Vector2{box.x + 24.0f, box.y + 22.0f}, theme::textDim);
        return;
    }
    const Vector2 medal{box.x + 44.0f, box.y + 35.0f};
    DrawCircleV(medal, 24.0f, nodeColor(next->type));
    DrawRing(medal, 22.0f, 25.0f, 0.0f, 360.0f, 32, theme::gold);
    decor::icon(res(), nodeIcon(next->type), medal, 13.0f, Color{250, 240, 216, 255});
    draw::text(res(), FontRole::Small, "Điểm đến tiếp theo — Tầng " + std::to_string(next->stageIndex) + ": " + next->typeLabel,
               Vector2{box.x + 82.0f, box.y + 12.0f}, theme::textDim);
    draw::text(res(), FontRole::Body, next->title, Vector2{box.x + 82.0f, box.y + 34.0f}, theme::text);
    // Combat node: the painted enemies waiting there, standing in the panel between the title and the hint, lit
    // from behind in the node's colour so the dark ones stay readable on the dark panel.
    const std::vector<std::string>& enemies = controller_.session().node(next->stageIndex).enemyIds();
    for (std::size_t i = 0; i < enemies.size(); ++i) {
        if (const Texture2D* figure = res().art(art::enemy(res(), enemies[i], false))) {
            const float offset = (static_cast<float>(i) - static_cast<float>(enemies.size() - 1) / 2.0f) * 62.0f;
            const Vector2 at{box.x + 470.0f + offset, box.y + 35.0f};
            draw::radialGlow(at, 40.0f, Fade(theme::lighten(nodeColor(next->type), 0.3f), 0.55f));
            DrawEllipse(static_cast<int>(at.x), static_cast<int>(box.y + 60.0f), 24.0f, 4.0f, Fade(BLACK, 0.5f));
            draw::picture(*figure, at, 58.0f);
        }
    }
    const std::string hint = "Nhấp vào nút đang phát sáng";
    draw::text(res(), FontRole::Small, hint,
               Vector2{box.x + box.width - 22.0f - draw::measure(res(), FontRole::Small, hint).x, box.y + 26.0f},
               decor::alpha(theme::gold, 0.6f + 0.4f * std::sin(clock_.time() * 3.0f)));
}

void MapScene::draw() const {
    decor::backdrop(decor::Mood::Map, clock_.time());
    drawBoard();
    drawPath();
    for (std::size_t i = 0; i < nodes_.size(); ++i) {
        drawNode(i);
    }
    drawDestination();
    deck_.draw(res());
    pause_.draw(res());
    drawRunStatusBar(res(), controller_.session(), catalog_, mouse_);
    if (hovered_) {
        const auto& node = nodes_[*hovered_];
        draw::tooltip(res(), "Tầng " + std::to_string(node.stageIndex) + " — " + node.typeLabel,
                       node.title + "\n" + stateLine(node.state), mouse_);
    }
    toast_.draw(res(), 590.0f);
    decor::sceneFade(clock_.progress(0.0f, 0.3f));
}

}  // namespace game::ui
