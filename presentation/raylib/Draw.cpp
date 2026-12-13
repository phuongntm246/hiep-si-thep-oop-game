#include "Draw.h"

#include <rlgl.h>

#include <algorithm>
#include <array>
#include <cmath>

namespace game::ui {

namespace theme {

Color rarity(core::Rarity rarity) {
    switch (rarity) {
        case core::Rarity::Basic:
            return Color{146, 146, 158, 255};
        case core::Rarity::Common:
            return Color{204, 208, 218, 255};
        case core::Rarity::Uncommon:
            return Color{96, 182, 246, 255};
        case core::Rarity::Rare:
            return Color{250, 204, 84, 255};
    }
    return textDim;
}

Color cardType(core::CardType type) {
    switch (type) {
        case core::CardType::Attack:
            return Color{176, 54, 50, 255};
        case core::CardType::Skill:
            return Color{46, 108, 172, 255};
        case core::CardType::Power:
            return Color{124, 74, 176, 255};
    }
    return button;
}

Color status(core::StatusType type) {
    switch (type) {
        case core::StatusType::Strength:
            return strength;
        case core::StatusType::Weak:
            return weak;
        case core::StatusType::Vulnerable:
            return vulnerable;
    }
    return accent;
}

Color lighten(Color c, float amount) {
    const auto mix = [amount](unsigned char v) {
        return static_cast<unsigned char>(std::clamp(static_cast<float>(v) + (255.0f - static_cast<float>(v)) * amount, 0.0f, 255.0f));
    };
    return Color{mix(c.r), mix(c.g), mix(c.b), c.a};
}

Color darken(Color c, float amount) {
    const auto mix = [amount](unsigned char v) {
        return static_cast<unsigned char>(std::clamp(static_cast<float>(v) * (1.0f - amount), 0.0f, 255.0f));
    };
    return Color{mix(c.r), mix(c.g), mix(c.b), c.a};
}

}  // namespace theme

namespace draw {

namespace {

constexpr float kSpacing = 0.0f;
constexpr float kLineFactor = 1.18f;
constexpr int kCornerSegments = 8;

float roundness(const app::Rect& r, float radius) {
    const float shortest = std::min(r.width, r.height);
    return shortest > 0.0f ? std::clamp(2.0f * radius / shortest, 0.0f, 1.0f) : 0.0f;
}

app::Rect grown(const app::Rect& r, float by) { return app::Rect{r.x - by, r.y - by, r.width + 2 * by, r.height + 2 * by}; }

Color mixColor(Color a, Color b, float t) {
    const auto mix = [t](unsigned char x, unsigned char y) {
        return static_cast<unsigned char>(static_cast<float>(x) + (static_cast<float>(y) - static_cast<float>(x)) * t);
    };
    return Color{mix(a.r, b.r), mix(a.g, b.g), mix(a.b, b.b), mix(a.a, b.a)};
}

// A font plus the pixel size to draw it at (baked size for normal text, any size for scaled card text).
struct Face {
    const Font* font;
    float size;
};

Face baked(const ResourceCache& res, FontRole role) { return Face{&res.font(role), res.fontSize(role)}; }

// The baked font whose size is closest to what ends up on screen (size * zoom), drawn at `size`.
Face sized(const ResourceCache& res, bool bold, float size, float zoom) {
    static constexpr std::array<FontRole, 3> kRegular{FontRole::Tiny, FontRole::Small, FontRole::Body};
    static constexpr std::array<FontRole, 3> kBold{FontRole::Label, FontRole::Heading, FontRole::Title};
    const float wanted = size * zoom;
    FontRole best = bold ? kBold[0] : kRegular[0];
    for (const FontRole role : bold ? kBold : kRegular) {
        if (std::fabs(res.fontSize(role) - wanted) < std::fabs(res.fontSize(best) - wanted)) {
            best = role;
        }
    }
    return Face{&res.font(best), size};
}

Vector2 measureFace(const Face& face, const std::string& str) {
    return MeasureTextEx(*face.font, str.c_str(), face.size, kSpacing);
}

void textFace(const Face& face, const std::string& str, Vector2 topLeft, Color color) {
    DrawTextEx(*face.font, str.c_str(), topLeft, face.size, kSpacing, color);
}

// One coloured word of rich text.
struct Word {
    std::string text;
    Color color;
};
struct Keyword {
    std::array<const char*, 3> words;  // unused slots are nullptr
    Color color;
};

constexpr std::array<Keyword, 16> kKeywords{{
    {{"Dễ", "tổn", "thương"}, theme::vulnerable},
    {{"dễ", "tổn", "thương"}, theme::vulnerable},
    {{"Sức", "mạnh", nullptr}, theme::strength},
    {{"sức", "mạnh", nullptr}, theme::strength},
    {{"Năng", "lượng", nullptr}, theme::energy},
    {{"năng", "lượng", nullptr}, theme::energy},
    {{"Tiêu", "hao", nullptr}, theme::accent},
    {{"Giáp", nullptr, nullptr}, theme::block},
    {{"giáp", nullptr, nullptr}, theme::block},
    {{"Yếu", nullptr, nullptr}, theme::weak},
    {{"Máu", nullptr, nullptr}, theme::bad},
    {{"HP", nullptr, nullptr}, theme::bad},
    {{"Vàng", nullptr, nullptr}, theme::gold},
    {{"Weak", nullptr, nullptr}, theme::weak},
    {{"Vulnerable", nullptr, nullptr}, theme::vulnerable},
    {{"Strength", nullptr, nullptr}, theme::strength},
}};

// The word without the punctuation glued to it, for keyword comparison.
std::string core(const std::string& word) {
    std::size_t begin = 0;
    std::size_t end = word.size();
    const auto punct = [](char c) { return std::string(".,;:!?()[]\"").find(c) != std::string::npos; };
    while (begin < end && punct(word[begin])) ++begin;
    while (end > begin && punct(word[end - 1])) --end;
    return word.substr(begin, end - begin);
}

bool hasDigit(const std::string& word) {
    return std::any_of(word.begin(), word.end(), [](char c) { return c >= '0' && c <= '9'; });
}

// Splits into lines of coloured words that fit maxWidth ('\n' forces a break).
std::vector<std::vector<Word>> richLines(const Face& face, const std::string& str, float maxWidth, Color base,
                                         Color numberColor) {
    std::vector<std::vector<Word>> lines(1);
    const float space = measureFace(face, " ").x;
    std::size_t paragraphStart = 0;
    while (paragraphStart <= str.size()) {
        const std::size_t paragraphEnd = std::min(str.find('\n', paragraphStart), str.size());
        std::vector<Word> words;
        std::size_t pos = paragraphStart;
        while (pos < paragraphEnd) {
            const std::size_t end = std::min(str.find(' ', pos), paragraphEnd);
            if (end > pos) {
                words.push_back(Word{str.substr(pos, end - pos), base});
            }
            pos = end + 1;
        }
        for (std::size_t i = 0; i < words.size(); ++i) {
            if (hasDigit(words[i].text)) {
                words[i].color = numberColor;
                continue;
            }
            for (const Keyword& keyword : kKeywords) {
                std::size_t n = 0;
                while (n < keyword.words.size() && keyword.words[n] != nullptr && i + n < words.size() &&
                       core(words[i + n].text) == keyword.words[n]) {
                    ++n;
                }
                if (n > 0 && (n == keyword.words.size() || keyword.words[n] == nullptr)) {
                    for (std::size_t k = 0; k < n; ++k) {
                        words[i + k].color = keyword.color;
                    }
                    i += n - 1;
                    break;
                }
            }
        }
        float x = 0.0f;
        for (Word& word : words) {
            const float w = measureFace(face, word.text).x;
            if (x > 0.0f && x + space + w > maxWidth) {
                lines.emplace_back();
                x = 0.0f;
            }
            x += (x > 0.0f ? space : 0.0f) + w;
            lines.back().push_back(std::move(word));
        }
        if (paragraphEnd >= str.size()) {
            break;
        }
        lines.emplace_back();
        paragraphStart = paragraphEnd + 1;
    }
    return lines;
}

float drawRich(const Face& face, const std::string& str, const app::Rect& box, Color base, bool center,
               Color numberColor, bool snap) {
    const float lineHeight = face.size * kLineFactor;
    const float space = measureFace(face, " ").x;
    float y = box.y;
    for (const std::vector<Word>& line : richLines(face, str, box.width, base, numberColor)) {
        float width = 0.0f;
        for (const Word& word : line) {
            width += measureFace(face, word.text).x;
        }
        width += space * static_cast<float>(line.empty() ? 0 : line.size() - 1);
        float x = center ? box.x + (box.width - width) / 2.0f : box.x;
        for (const Word& word : line) {
            textFace(face, word.text, snap ? Vector2{std::round(x), std::round(y)} : Vector2{x, y}, word.color);
            x += measureFace(face, word.text).x + space;
        }
        y += lineHeight;
    }
    return y - box.y;
}

void texturedQuad(const Texture2D& texture, Vector2 center, float size, float rotationDeg, Color top, Color bottom) {
    const float h = size / 2.0f;
    rlSetTexture(texture.id);
    rlPushMatrix();
    rlTranslatef(center.x, center.y, 0.0f);
    rlRotatef(rotationDeg, 0.0f, 0.0f, 1.0f);
    rlBegin(RL_QUADS);
    rlNormal3f(0.0f, 0.0f, 1.0f);
    rlColor4ub(top.r, top.g, top.b, top.a);
    rlTexCoord2f(0.0f, 0.0f);
    rlVertex2f(-h, -h);
    rlColor4ub(bottom.r, bottom.g, bottom.b, bottom.a);
    rlTexCoord2f(0.0f, 1.0f);
    rlVertex2f(-h, h);
    rlTexCoord2f(1.0f, 1.0f);
    rlVertex2f(h, h);
    rlColor4ub(top.r, top.g, top.b, top.a);
    rlTexCoord2f(1.0f, 0.0f);
    rlVertex2f(h, -h);
    rlEnd();
    rlPopMatrix();
    rlSetTexture(0);
}

// Stand-in for a missing icon: a ring with a diamond.
void fallbackGlyph(Vector2 center, float size, Color tint) {
    const float r = size * 0.36f;
    DrawRing(center, r * 0.78f, r, 0.0f, 360.0f, 32, tint);
    DrawPoly(center, 4, r * 0.45f, 0.0f, tint);
}

}  // namespace

Rectangle rl(const app::Rect& r) { return Rectangle{r.x, r.y, r.width, r.height}; }

Vector2 rl(app::Vec2 v) { return Vector2{v.x, v.y}; }

app::Rect rect(float x, float y, float w, float h) { return app::Rect{x, y, w, h}; }

Vector2 measure(const ResourceCache& res, FontRole role, const std::string& str) {
    return MeasureTextEx(res.font(role), str.c_str(), res.fontSize(role), kSpacing);
}

void text(const ResourceCache& res, FontRole role, const std::string& str, Vector2 topLeft, Color color) {
    // Whole pixels keep the baked glyphs crisp.
    DrawTextEx(res.font(role), str.c_str(), Vector2{std::round(topLeft.x), std::round(topLeft.y)}, res.fontSize(role),
               kSpacing, color);
}

void textCentered(const ResourceCache& res, FontRole role, const std::string& str, Vector2 center, Color color) {
    const Vector2 size = measure(res, role, str);
    text(res, role, str, Vector2{center.x - size.x / 2.0f, center.y - size.y / 2.0f}, color);
}

void textInBox(const ResourceCache& res, FontRole role, const std::string& str, const app::Rect& box, Color color) {
    textCentered(res, role, str, Vector2{box.x + box.width / 2.0f, box.y + box.height / 2.0f}, color);
}

void textShadowed(const ResourceCache& res, FontRole role, const std::string& str, Vector2 center, Color color) {
    const float d = res.fontSize(role) >= 28.0f ? 2.0f : 1.0f;
    const Color dark = Fade(theme::ink, 0.85f * static_cast<float>(color.a) / 255.0f);
    for (const Vector2 o : {Vector2{-d, 0}, Vector2{d, 0}, Vector2{0, -d}, Vector2{0, d}, Vector2{d, d + 1.0f}}) {
        textCentered(res, role, str, Vector2{center.x + o.x, center.y + o.y}, dark);
    }
    textCentered(res, role, str, center, color);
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
    const float lineHeight = res.fontSize(role) * kLineFactor;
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

float richText(const ResourceCache& res, FontRole role, const std::string& str, const app::Rect& box, Color base,
               bool center, Color numberColor) {
    return drawRich(baked(res, role), str, box, base, center, numberColor, true);
}

float richTextHeight(const ResourceCache& res, FontRole role, const std::string& str, float maxWidth) {
    return static_cast<float>(richLines(baked(res, role), str, maxWidth, theme::text, theme::number).size()) *
           res.fontSize(role) * kLineFactor;
}

Vector2 measureSized(const ResourceCache& res, bool bold, float size, float zoom, const std::string& str) {
    return measureFace(sized(res, bold, size, zoom), str);
}

void textSized(const ResourceCache& res, bool bold, float size, float zoom, const std::string& str, Vector2 center,
               Color color, bool shadow) {
    const Face face = sized(res, bold, size, zoom);
    const Vector2 extent = measureFace(face, str);
    const Vector2 at{center.x - extent.x / 2.0f, center.y - extent.y / 2.0f};
    if (shadow) {
        textFace(face, str, Vector2{at.x + size * 0.06f, at.y + size * 0.09f},
                 Fade(theme::ink, 0.85f * static_cast<float>(color.a) / 255.0f));
    }
    textFace(face, str, at, color);
}

float richTextSized(const ResourceCache& res, float size, float zoom, const std::string& str, const app::Rect& box,
                    Color base, bool center, Color numberColor) {
    return drawRich(sized(res, false, size, zoom), str, box, base, center, numberColor, false);
}

float richTextHeightSized(const ResourceCache& res, float size, float zoom, const std::string& str, float maxWidth) {
    return static_cast<float>(richLines(sized(res, false, size, zoom), str, maxWidth, theme::text, theme::number).size()) *
           size * kLineFactor;
}

void softShadow(const app::Rect& r, float radius, float spread, float alpha) {
    constexpr int kLayers = 6;
    for (int i = kLayers; i >= 1; --i) {
        const float grow = spread * static_cast<float>(i) / static_cast<float>(kLayers);
        const app::Rect layer{r.x - grow, r.y - grow + spread * 0.35f, r.width + 2 * grow, r.height + 2 * grow};
        DrawRectangleRounded(rl(layer), roundness(layer, radius + grow), kCornerSegments,
                             Fade(BLACK, alpha / static_cast<float>(kLayers)));
    }
}

void gradientRounded(const app::Rect& r, float radius, Color top, Color bottom) {
    if (r.width <= 0.0f || r.height <= 0.0f) {
        return;
    }
    radius = std::clamp(radius, 0.0f, std::min(r.width, r.height) / 2.0f);
    // Perimeter of the rounded rectangle, clockwise on screen, starting at the top-left corner arc.
    std::array<Vector2, 4 * (kCornerSegments + 1)> points{};
    const std::array<Vector2, 4> centers{{{r.x + radius, r.y + radius},
                                          {r.x + r.width - radius, r.y + radius},
                                          {r.x + r.width - radius, r.y + r.height - radius},
                                          {r.x + radius, r.y + r.height - radius}}};
    std::size_t count = 0;
    for (std::size_t corner = 0; corner < 4; ++corner) {
        const float start = 180.0f + 90.0f * static_cast<float>(corner);
        for (int s = 0; s <= kCornerSegments; ++s) {
            const float angle = (start + 90.0f * static_cast<float>(s) / kCornerSegments) * DEG2RAD;
            points[count++] = Vector2{centers[corner].x + std::cos(angle) * radius,
                                      centers[corner].y + std::sin(angle) * radius};
        }
    }
    const auto colorAt = [&](float y) { return mixColor(top, bottom, std::clamp((y - r.y) / r.height, 0.0f, 1.0f)); };
    const Vector2 center{r.x + r.width / 2.0f, r.y + r.height / 2.0f};
    const Color mid = colorAt(center.y);
    rlBegin(RL_TRIANGLES);
    for (std::size_t i = 0; i < count; ++i) {
        const Vector2 a = points[i];
        const Vector2 b = points[(i + 1) % count];
        const Color ca = colorAt(a.y);
        const Color cb = colorAt(b.y);
        rlColor4ub(mid.r, mid.g, mid.b, mid.a);
        rlVertex2f(center.x, center.y);
        rlColor4ub(cb.r, cb.g, cb.b, cb.a);
        rlVertex2f(b.x, b.y);
        rlColor4ub(ca.r, ca.g, ca.b, ca.a);
        rlVertex2f(a.x, a.y);
    }
    rlEnd();
}

void roundedOutline(const app::Rect& r, float radius, float thickness, Color color) {
    if (r.width <= 0.0f || r.height <= 0.0f) {
        return;
    }
    // raylib draws the outline inwards from the rectangle's edge, so it stays inside `r`.
    DrawRectangleRoundedLinesEx(rl(r), roundness(r, radius), kCornerSegments, thickness, color);
}

void panel(const app::Rect& r, const PanelStyle& style) {
    if (style.shadow > 0.0f) {
        softShadow(r, style.radius, style.shadow);
    }
    gradientRounded(r, style.radius, style.top, style.bottom);
    roundedOutline(r, style.radius, style.borderWidth, style.border);
    // Inner bevel: a light line under the top edge, a dark one inside the border.
    const app::Rect inner = grown(r, -style.borderWidth);
    roundedOutline(inner, std::max(style.radius - style.borderWidth, 0.0f), 1.0f, Fade(BLACK, 0.35f));
    if (r.width > 4.0f * style.radius) {
        DrawRectangleGradientH(static_cast<int>(r.x + style.radius), static_cast<int>(r.y + style.borderWidth + 1.0f),
                               static_cast<int>(r.width / 2.0f - style.radius), 1, Fade(WHITE, 0.0f), theme::highlight);
        DrawRectangleGradientH(static_cast<int>(r.x + r.width / 2.0f), static_cast<int>(r.y + style.borderWidth + 1.0f),
                               static_cast<int>(r.width / 2.0f - style.radius), 1, theme::highlight, Fade(WHITE, 0.0f));
    }
}

void panel(const app::Rect& r, Color fill, Color border) {
    PanelStyle style;
    style.top = Color{theme::lighten(fill, 0.09f).r, theme::lighten(fill, 0.09f).g, theme::lighten(fill, 0.09f).b, fill.a};
    style.bottom = theme::darken(fill, 0.18f);
    style.border = border;
    style.radius = std::min(12.0f, std::min(r.width, r.height) * 0.22f);
    style.shadow = fill.a == 255 ? std::min(12.0f, std::min(r.width, r.height) * 0.2f) : 0.0f;
    panel(r, style);
}

void frame(const app::Rect& r, Color metal, float radius) {
    roundedOutline(r, radius, 3.0f, theme::darken(metal, 0.45f));
    roundedOutline(grown(r, -1.0f), std::max(radius - 1.0f, 0.0f), 1.5f, metal);
    roundedOutline(grown(r, -6.0f), std::max(radius - 6.0f, 0.0f), 1.0f, Fade(metal, 0.45f));
    const float inset = std::max(radius * 0.5f, 5.0f);
    for (const Vector2 c : {Vector2{r.x + inset, r.y + inset}, Vector2{r.x + r.width - inset, r.y + inset},
                            Vector2{r.x + inset, r.y + r.height - inset},
                            Vector2{r.x + r.width - inset, r.y + r.height - inset}}) {
        DrawPoly(c, 4, 5.5f, 0.0f, theme::darken(metal, 0.5f));
        DrawPoly(c, 4, 3.8f, 0.0f, theme::lighten(metal, 0.25f));
    }
}

void glow(const app::Rect& r, float radius, Color color, float size) {
    constexpr int kLayers = 5;
    // Stacked translucent outlines growing outwards: brightest next to the edge, fading with distance.
    for (int i = 1; i <= kLayers; ++i) {
        const float thick = size * static_cast<float>(i) / static_cast<float>(kLayers);
        const app::Rect outer = grown(r, thick);
        DrawRectangleRoundedLinesEx(rl(outer), roundness(outer, radius + thick), kCornerSegments, thick,
                                    Fade(color, 0.17f * static_cast<float>(color.a) / 255.0f));
    }
    const app::Rect edge = grown(r, 2.0f);
    DrawRectangleRoundedLinesEx(rl(edge), roundness(edge, radius + 2.0f), kCornerSegments, 2.0f, color);
}

void glowCircle(Vector2 center, float radius, Color color, float size) {
    constexpr int kLayers = 5;
    for (int i = 1; i <= kLayers; ++i) {
        const float thick = size * static_cast<float>(i) / static_cast<float>(kLayers);
        DrawRing(center, radius, radius + thick, 0.0f, 360.0f, 48, Fade(color, 0.16f * static_cast<float>(color.a) / 255.0f));
    }
}

void radialGlow(Vector2 center, float radius, Color inner) { DrawCircleGradient(center, radius, inner, Fade(inner, 0.0f)); }

void shadeScreen(Color color) {
    DrawRectangle(0, 0, static_cast<int>(app::kScreenWidth), static_cast<int>(app::kScreenHeight), color);
}

void vignette(float strength) {
    const int w = static_cast<int>(app::kScreenWidth);
    const int h = static_cast<int>(app::kScreenHeight);
    const Color dark = Fade(BLACK, std::clamp(strength, 0.0f, 1.0f));
    const Color clear = Fade(BLACK, 0.0f);
    DrawRectangleGradientH(0, 0, 220, h, dark, clear);
    DrawRectangleGradientH(w - 220, 0, 220, h, clear, dark);
    DrawRectangleGradientV(0, 0, w, 130, dark, clear);
    DrawRectangleGradientV(0, h - 150, w, 150, clear, dark);
}

void backdrop(float time, Color tint) {
    const int w = static_cast<int>(app::kScreenWidth);
    const int h = static_cast<int>(app::kScreenHeight);
    DrawRectangleGradientV(0, 0, w, h, tint, theme::background);
    radialGlow(Vector2{app::kScreenWidth / 2.0f, 150.0f}, 620.0f, Fade(theme::lighten(tint, 0.25f), 0.28f));
    // Slow light shafts from the top.
    for (int i = 0; i < 5; ++i) {
        const float sway = 26.0f * std::sin(time * 0.25f + static_cast<float>(i) * 1.7f);
        const float x = 140.0f + 250.0f * static_cast<float>(i) + sway;
        const Color light = Fade(theme::parchment, 0.028f + 0.012f * std::sin(time * 0.6f + static_cast<float>(i)));
        DrawTriangle(Vector2{x, -10.0f}, Vector2{x - 150.0f, app::kScreenHeight}, Vector2{x + 60.0f, app::kScreenHeight}, light);
    }
    // Drifting embers.
    for (int i = 0; i < 26; ++i) {
        const float seed = static_cast<float>(i) * 12.9898f;
        const float speed = 14.0f + 10.0f * std::fmod(seed, 1.7f);
        const float y = app::kScreenHeight - std::fmod(time * speed + seed * 53.0f, app::kScreenHeight + 40.0f);
        const float x = std::fmod(seed * 97.0f, app::kScreenWidth) + 18.0f * std::sin(time * 0.7f + seed);
        const float twinkle = 0.35f + 0.3f * std::sin(time * 2.0f + seed);
        DrawCircleV(Vector2{x, y}, 1.6f + std::fmod(seed, 1.5f), Fade(theme::energy, twinkle * 0.5f));
    }
    vignette(0.62f);
}

void backgroundGradient() { backdrop(static_cast<float>(GetTime())); }

void bar(const app::Rect& r, int value, int max, Color fill, Color back) {
    const float ratio = max > 0 ? std::clamp(static_cast<float>(value) / static_cast<float>(max), 0.0f, 1.0f) : 0.0f;
    gradientBar(r, ratio, fill, back);
}

void gradientBar(const app::Rect& r, float ratio, Color fill, Color back) {
    const float radius = r.height / 2.0f;
    DrawRectangleRounded(rl(grown(r, 2.0f)), 1.0f, kCornerSegments, theme::ink);
    gradientRounded(r, radius, theme::darken(back, 0.25f), back);
    ratio = std::clamp(ratio, 0.0f, 1.0f);
    if (ratio > 0.0f) {
        const app::Rect filled{r.x, r.y, std::max(r.width * ratio, std::min(r.height, r.width)), r.height};
        gradientRounded(filled, radius, theme::lighten(fill, 0.22f), theme::darken(fill, 0.22f));
        const app::Rect gloss{filled.x + radius * 0.5f, filled.y + 2.0f, filled.width - radius, r.height * 0.28f};
        if (gloss.width > 0.0f) {
            DrawRectangleRounded(rl(gloss), 1.0f, 4, Fade(WHITE, 0.22f));
        }
    }
}

app::Rect pill(const ResourceCache& res, FontRole role, const std::string& str, Vector2 center, Color fill,
               Color textColor) {
    const Vector2 size = measure(res, role, str);
    const app::Rect box{center.x - size.x / 2.0f - 12.0f, center.y - size.y / 2.0f - 3.0f, size.x + 24.0f, size.y + 6.0f};
    DrawRectangleRounded(rl(grown(box, 1.5f)), 1.0f, kCornerSegments, Fade(theme::ink, 0.8f * static_cast<float>(fill.a) / 255.0f));
    gradientRounded(box, box.height / 2.0f, theme::lighten(fill, 0.12f), theme::darken(fill, 0.2f));
    textCentered(res, role, str, center, textColor);
    return box;
}

void tooltip(const ResourceCache& res, const std::string& title, const std::string& body, app::Vec2 anchor,
             Color titleColor) {
    constexpr float kMaxWidth = 330.0f;
    constexpr float kPad = 12.0f;
    const float titleHeight = title.empty() ? 0.0f : res.fontSize(FontRole::Label) * kLineFactor + 4.0f;
    float width = title.empty() ? 0.0f : measure(res, FontRole::Label, title).x;
    for (const std::vector<Word>& line : richLines(baked(res, FontRole::Small), body, kMaxWidth, theme::text, theme::number)) {
        float w = 0.0f;
        for (const Word& word : line) {
            w += measure(res, FontRole::Small, word.text).x + measure(res, FontRole::Small, " ").x;
        }
        width = std::max(width, w);
    }
    width = std::min(width, kMaxWidth);
    const float bodyHeight = body.empty() ? 0.0f : richTextHeight(res, FontRole::Small, body, kMaxWidth);
    app::Rect box{anchor.x + 18.0f, anchor.y + 20.0f, width + 2 * kPad, titleHeight + bodyHeight + 2 * kPad};
    if (box.x + box.width > app::kScreenWidth - 8.0f) {
        box.x = std::max(8.0f, anchor.x - 12.0f - box.width);
    }
    if (box.y + box.height > app::kScreenHeight - 8.0f) {
        box.y = std::max(8.0f, anchor.y - 12.0f - box.height);
    }
    PanelStyle style;
    style.top = Color{44, 40, 60, 250};
    style.bottom = Color{20, 18, 30, 250};
    style.border = Fade(titleColor, 0.75f);
    style.radius = 8.0f;
    style.shadow = 10.0f;
    style.borderWidth = 1.5f;
    panel(box, style);
    if (!title.empty()) {
        text(res, FontRole::Label, title, Vector2{box.x + kPad, box.y + kPad - 2.0f}, titleColor);
    }
    richText(res, FontRole::Small, body, app::Rect{box.x + kPad, box.y + kPad + titleHeight, kMaxWidth, bodyHeight},
             theme::text, false);
}

void icon(const ResourceCache& res, const std::string& name, Vector2 center, float size, Color tint, float rotationDeg) {
    if (const Texture2D* texture = res.icon(name)) {
        texturedQuad(*texture, center, size, rotationDeg, tint, tint);
    } else {
        fallbackGlyph(center, size, tint);
    }
}

void iconShaded(const ResourceCache& res, const std::string& name, Vector2 center, float size, Color top, Color bottom,
                float rotationDeg, float alpha) {
    const Texture2D* texture = res.icon(name);
    if (texture == nullptr) {
        fallbackGlyph(center, size, Fade(top, alpha));
        return;
    }
    const float d = std::max(1.5f, size * 0.025f);
    const Color dark = Fade(theme::ink, 0.75f * alpha);
    texturedQuad(*texture, Vector2{center.x + d, center.y + d * 1.6f}, size, rotationDeg, dark, dark);
    texturedQuad(*texture, center, size, rotationDeg, Fade(top, alpha), Fade(bottom, alpha));
}

namespace {
void medallionBase(Vector2 center, float radius, Color fill, Color ring) {
    DrawCircleV(Vector2{center.x, center.y + radius * 0.12f}, radius + 3.0f, Fade(BLACK, 0.45f));
    DrawCircleV(center, radius + 2.0f, theme::darken(ring, 0.55f));
    DrawCircleV(center, radius, ring);
    DrawCircleGradient(Vector2{center.x, center.y - radius * 0.25f}, radius - 2.5f, theme::lighten(fill, 0.18f),
                       theme::darken(fill, 0.25f));
}
}  // namespace

void medallion(const ResourceCache& res, const std::string& iconName, Vector2 center, float radius, Color fill,
               Color ring, Color iconTint) {
    medallionBase(center, radius, fill, ring);
    icon(res, iconName, Vector2{center.x + 1.0f, center.y + 1.5f}, radius * 1.3f, Fade(theme::ink, 0.6f));
    icon(res, iconName, center, radius * 1.3f, iconTint);
}

void artMedallion(const ResourceCache& res, const std::string& artName, const std::string& iconName, Vector2 center,
                  float radius, Color fill, Color ring) {
    const Texture2D* texture = res.art(artName);
    if (texture == nullptr) {
        medallion(res, iconName, center, radius, fill, ring);
        return;
    }
    medallionBase(center, radius, fill, ring);
    const float height = radius * 1.55f;
    picture(*texture, Vector2{center.x + 1.5f, center.y + 2.5f}, height, Fade(theme::ink, 0.55f));
    picture(*texture, center, height);
}

void picture(const Texture2D& texture, Vector2 center, float height, Color tint, float rotationDeg) {
    const float width = height * static_cast<float>(texture.width) / static_cast<float>(std::max(texture.height, 1));
    DrawTexturePro(texture, Rectangle{0.0f, 0.0f, static_cast<float>(texture.width), static_cast<float>(texture.height)},
                   Rectangle{center.x, center.y, width, height}, Vector2{width / 2.0f, height / 2.0f}, rotationDeg, tint);
}

}  // namespace draw

namespace icons {

namespace {
std::string withFallback(const ResourceCache& res, const char* family, const std::string& id) {
    std::string name = std::string(family) + "_" + id;
    return res.icon(name) != nullptr ? name : std::string(family) + "_default";
}
}  // namespace

std::string card(const ResourceCache& res, const std::string& cardId) { return withFallback(res, "card", cardId); }
std::string enemy(const ResourceCache& res, const std::string& enemyId) { return withFallback(res, "enemy", enemyId); }
std::string relic(const ResourceCache& res, const std::string& relicId) { return withFallback(res, "relic", relicId); }
std::string potion(const ResourceCache& res, const std::string& potionId) { return withFallback(res, "potion", potionId); }

const char* status(core::StatusType type) {
    switch (type) {
        case core::StatusType::Strength:
            return "status_strength";
        case core::StatusType::Weak:
            return "status_weak";
        case core::StatusType::Vulnerable:
            return "status_vulnerable";
    }
    return "star";
}

}  // namespace icons

namespace art {

std::string enemy(const ResourceCache& res, const std::string& enemyId, bool phase2) {
    std::string name = "enemy_" + enemyId;
    if (phase2 && res.art(name + "_phase2") != nullptr) {
        name += "_phase2";
    }
    return name;
}

std::string relicFor(const ResourceCache& res, const std::string& relicId) {
    return res.icon("relic_" + relicId) != nullptr ? std::string() : std::string(kRelic);
}

std::string potionFor(const ResourceCache& res, const std::string& potionId) {
    return res.icon("potion_" + potionId) != nullptr ? std::string() : std::string(kPotion);
}

}  // namespace art

}  // namespace game::ui
