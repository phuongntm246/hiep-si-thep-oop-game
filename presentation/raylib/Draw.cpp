#include "Draw.h"

#include <algorithm>

namespace game::ui::draw {

namespace {

constexpr float kSpacing = 0.0f;
constexpr int kVirtualWidth = 1280;
constexpr int kVirtualHeight = 720;

}  // namespace

Rectangle rl(const app::Rect& r) { return Rectangle{r.x, r.y, r.width, r.height}; }

Vector2 rl(app::Vec2 v) { return Vector2{v.x, v.y}; }

app::Rect rect(float x, float y, float w, float h) { return app::Rect{x, y, w, h}; }

Vector2 measure(const ResourceCache& res, FontRole role, const std::string& str) {
    return MeasureTextEx(res.font(role), str.c_str(), res.fontSize(role), kSpacing);
}

void text(const ResourceCache& res, FontRole role, const std::string& str, Vector2 topLeft, Color color) {
    DrawTextEx(res.font(role), str.c_str(), topLeft, res.fontSize(role), kSpacing, color);
}

void textCentered(const ResourceCache& res, FontRole role, const std::string& str, Vector2 center, Color color) {
    const Vector2 size = measure(res, role, str);
    text(res, role, str, Vector2{center.x - size.x / 2.0f, center.y - size.y / 2.0f}, color);
}

void textInBox(const ResourceCache& res, FontRole role, const std::string& str, const app::Rect& box, Color color) {
    textCentered(res, role, str, Vector2{box.x + box.width / 2.0f, box.y + box.height / 2.0f}, color);
}

std::vector<std::string> wrapLines(const ResourceCache& res, FontRole role, const std::string& str, float maxWidth) {
    std::vector<std::string> lines;
    std::string line;
    std::size_t pos = 0;
    while (pos <= str.size()) {
        const std::size_t next = str.find_first_of(" \n", pos);
        const std::size_t end = next == std::string::npos ? str.size() : next;
        const std::string word = str.substr(pos, end - pos);
        const std::string candidate = line.empty() ? word : line + " " + word;
        if (!line.empty() && measure(res, role, candidate).x > maxWidth) {
            lines.push_back(line);
            line = word;
        } else {
            line = candidate;
        }
        if (next != std::string::npos && str[next] == '\n') {
            lines.push_back(line);
            line.clear();
        }
        if (next == std::string::npos) {
            break;
        }
        pos = next + 1;
    }
    if (!line.empty()) {
        lines.push_back(line);
    }
    return lines;
}

float wrapped(const ResourceCache& res, FontRole role, const std::string& str, const app::Rect& box, Color color,
              bool center) {
    const float lineHeight = res.fontSize(role) * 1.15f;
    float y = box.y;
    for (const std::string& line : wrapLines(res, role, str, box.width)) {
        if (center) {
            const float width = measure(res, role, line).x;
            text(res, role, line, Vector2{box.x + (box.width - width) / 2.0f, y}, color);
        } else {
            text(res, role, line, Vector2{box.x, y}, color);
        }
        y += lineHeight;
    }
    return y - box.y;
}

void panel(const app::Rect& r, Color fill, Color border) {
    DrawRectangleRounded(rl(r), 0.08f, 8, fill);
    DrawRectangleRoundedLinesEx(rl(r), 0.08f, 8, 2.0f, border);
}

void shadeScreen(Color color) { DrawRectangle(0, 0, kVirtualWidth, kVirtualHeight, color); }

void bar(const app::Rect& r, int value, int max, Color fill, Color back) {
    DrawRectangleRec(rl(r), back);
    const float ratio = max > 0 ? std::clamp(static_cast<float>(value) / static_cast<float>(max), 0.0f, 1.0f) : 0.0f;
    DrawRectangleRec(Rectangle{r.x, r.y, r.width * ratio, r.height}, fill);
    DrawRectangleLinesEx(rl(r), 1.0f, Color{0, 0, 0, 160});
}

void backgroundGradient() {
    DrawRectangleGradientV(0, 0, kVirtualWidth, kVirtualHeight, theme::backgroundTop, theme::background);
}

}  // namespace game::ui::draw
