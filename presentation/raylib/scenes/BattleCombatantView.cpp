#include "scenes/BattleCombatantView.h"

#include "Draw.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <map>

namespace game::ui {

namespace {

constexpr float kHitSeconds = 0.38f;
constexpr float kFlashSeconds = 0.7f;
constexpr float kLungeSeconds = 0.32f;
constexpr float kTrailHoldSeconds = 0.35f;
constexpr float kBadgeSize = 30.0f;
constexpr float kBadgeGap = 5.0f;

}  // namespace

void CombatantView::update(float dtSeconds, int shownHp) {
    hit_.update(dtSeconds);
    flash_.update(dtSeconds);
    lunge_.update(dtSeconds);
    const float hp = static_cast<float>(shownHp);
    if (trailHp_ < 0.0f || hp >= trailHp_) {
        trailHp_ = hp;  // first frame, or healed: nothing to trail
    } else {
        if (shownHp != lastHp_) {
            trailHold_ = kTrailHoldSeconds;
        }
        trailHold_ -= dtSeconds;
        if (trailHold_ <= 0.0f) {
            trailHp_ = std::max(hp, trailHp_ - std::max(18.0f, (trailHp_ - hp) * 4.0f) * dtSeconds);
        }
    }
    lastHp_ = shownHp;
}

void CombatantView::hit() { hit_.start(kHitSeconds); }

void CombatantView::flash() { flash_.start(kFlashSeconds); }

void CombatantView::lunge() { lunge_.start(kLungeSeconds); }

Vector2 CombatantView::figureCenter(const CombatantFrame& frame) const {
    float x = frame.box.x + frame.box.width / 2.0f;
    const float y = frame.box.y + frame.box.height - figureSize() / 2.0f - 6.0f;
    if (hit_.active()) {
        x += 11.0f * (1.0f - hit_.t()) * std::sin(hit_.t() * 42.0f);
    }
    if (lunge_.active()) {
        x += facing() * 48.0f * ease::bump(lunge_.t());
    }
    return Vector2{x, y};
}

app::Rect CombatantView::healthBar(const app::Rect& box) {
    return app::Rect{box.x + 12.0f, box.y + box.height + 10.0f, box.width - 24.0f, 16.0f};
}

app::Rect CombatantView::statusBadge(const app::Rect& box, std::size_t index, std::size_t count) {
    const float total = static_cast<float>(count) * kBadgeSize + static_cast<float>(count > 0 ? count - 1 : 0) * kBadgeGap;
    const float left = box.x + box.width / 2.0f - total / 2.0f;
    return app::Rect{left + static_cast<float>(index) * (kBadgeSize + kBadgeGap), healthBar(box).y + 46.0f, kBadgeSize,
                     kBadgeSize};
}

void CombatantView::draw(const ResourceCache& res, const CombatantFrame& frame) const {
    const float size = figureSize();
    const float breath = std::sin(frame.time * 2.1f + frame.box.x * 0.01f);
    const Vector2 center = figureCenter(frame);
    const float groundY = frame.box.y + frame.box.height - 2.0f;
    const std::string art = artName(res);
    const Texture2D* picture = res.art(art);
    const float shadowRadius = picture != nullptr ? size * static_cast<float>(picture->width) /
                                                        static_cast<float>(std::max(picture->height, 1)) * 0.42f
                                                  : size * 0.36f;

    drawAura(frame, center);
    if (frame.targeted) {
        draw::radialGlow(center, size * 0.72f, Fade(theme::gold, 0.30f * frame.alpha));
    }
    DrawEllipse(static_cast<int>(center.x), static_cast<int>(groundY), shadowRadius * (1.0f - 0.03f * breath), 11.0f,
                Fade(BLACK, 0.5f * frame.alpha));
    if (picture != nullptr) {
        drawPainted(*picture, res.silhouette(art), frame, center, breath);
    } else {
        drawIcon(res, frame, center, breath);
    }
    if (frame.targeted) {
        // Corner brackets around the slot.
        const app::Rect b = frame.box;
        const float len = 22.0f;
        const float pulse = 3.0f * std::sin(frame.time * 6.0f);
        const Color c = theme::gold;
        const float l = b.x - pulse;
        const float r = b.x + b.width + pulse;
        const float t = b.y - pulse;
        const float bt = b.y + b.height + pulse;
        for (const auto& [px, py, dx, dy] : std::array<std::array<float, 4>, 4>{
                 {{l, t, 1.0f, 1.0f}, {r, t, -1.0f, 1.0f}, {l, bt, 1.0f, -1.0f}, {r, bt, -1.0f, -1.0f}}}) {
            DrawLineEx(Vector2{px, py}, Vector2{px + dx * len, py}, 4.0f, c);
            DrawLineEx(Vector2{px, py}, Vector2{px, py + dy * len}, 4.0f, c);
        }
    }
    if (frame.alpha >= 0.99f) {
        drawHealth(res, frame);
        drawStatuses(res, frame);
    }
}

void CombatantView::drawPainted(const Texture2D& picture, const Texture2D* silhouette, const CombatantFrame& frame,
                                Vector2 center, float breath) const {
    // Breathing stretches the figure up from its feet (they stay on the floor); a lunge leans it into the attack.
    const float size = figureSize();
    const float aspect = static_cast<float>(picture.width) / static_cast<float>(std::max(picture.height, 1));
    const float height = size * (1.0f + 0.012f * breath);
    const float width = size * aspect * (1.0f - 0.006f * breath);
    const float lean = lunge_.active() ? facing() * 5.0f * ease::bump(lunge_.t()) : 0.0f;
    const Rectangle source{0.0f, 0.0f, static_cast<float>(picture.width), static_cast<float>(picture.height)};
    const Rectangle dest{center.x, center.y + size / 2.0f, width, height};
    const Vector2 feet{width / 2.0f, height};
    DrawTexturePro(picture, source, dest, feet, lean, Fade(WHITE, frame.alpha));
    const float hitFlash = hit_.active() ? 0.8f * (1.0f - hit_.t()) : 0.0f;
    const float formFlash = flash_.active() ? 1.0f - flash_.t() : 0.0f;
    if (silhouette != nullptr && std::max(hitFlash, formFlash) > 0.0f) {
        DrawTexturePro(*silhouette, source, dest, feet, lean, Fade(WHITE, std::max(hitFlash, formFlash) * frame.alpha));
    }
}

void CombatantView::drawIcon(const ResourceCache& res, const CombatantFrame& frame, Vector2 center, float breath) const {
    // Rim light from the upper left, body gradient, then the hit flash on top.
    center.y += 2.5f * breath;
    const Color body = bodyColor();
    const float drawn = figureSize() * (1.0f + 0.012f * breath);
    const std::string icon = iconName(res);
    draw::icon(res, icon, Vector2{center.x - 2.5f, center.y - 2.5f}, drawn, Fade(theme::lighten(body, 0.7f), 0.55f * frame.alpha));
    draw::iconShaded(res, icon, center, drawn, theme::lighten(body, 0.28f), theme::darken(body, 0.42f), 0.0f, frame.alpha);
    const float flash = std::max(hit_.active() ? 1.0f - hit_.t() : 0.0f, flash_.active() ? 1.0f - flash_.t() : 0.0f);
    if (flash > 0.0f) {
        draw::icon(res, icon, center, drawn, Fade(WHITE, flash * frame.alpha));
    }
}

void CombatantView::drawHealth(const ResourceCache& res, const CombatantFrame& frame) const {
    const app::Rect bar = healthBar(frame.box);
    const float maxHp = static_cast<float>(std::max(frame.maxHp, 1));
    const bool shielded = frame.block > 0;
    if (shielded) {
        draw::glow(app::Rect{bar.x - 2.0f, bar.y - 2.0f, bar.width + 4.0f, bar.height + 4.0f}, bar.height / 2.0f + 2.0f,
                   theme::block, 6.0f);
    }
    draw::gradientBar(bar, 0.0f, theme::hp, theme::hpBack);
    const float trail = std::clamp(trailHp_ / maxHp, 0.0f, 1.0f);
    const float ratio = std::clamp(static_cast<float>(frame.hp) / maxHp, 0.0f, 1.0f);
    if (trail > ratio) {
        const app::Rect lost{bar.x, bar.y, std::max(bar.width * trail, bar.height), bar.height};
        draw::gradientRounded(lost, bar.height / 2.0f, Color{255, 236, 190, 255}, Color{226, 170, 110, 255});
    }
    if (ratio > 0.0f) {
        const app::Rect filled{bar.x, bar.y, std::max(bar.width * ratio, bar.height), bar.height};
        const Color fill = shielded ? Color{86, 132, 206, 255} : theme::hp;  // a shielded bar reads blue
        draw::gradientRounded(filled, bar.height / 2.0f, theme::lighten(fill, 0.25f), theme::darken(fill, 0.25f));
        DrawRectangleRounded(Rectangle{filled.x + 5.0f, filled.y + 2.0f, std::max(filled.width - 10.0f, 1.0f), 4.0f}, 1.0f, 4,
                             Fade(WHITE, 0.25f));
    }
    draw::textShadowed(res, FontRole::Small, std::to_string(frame.hp) + "/" + std::to_string(frame.maxHp),
                       Vector2{bar.x + bar.width / 2.0f, bar.y + bar.height / 2.0f - 1.0f}, theme::text);
    if (shielded) {
        const Vector2 c{bar.x - 6.0f, bar.y + bar.height / 2.0f};
        draw::icon(res, "shield", Vector2{c.x + 1.0f, c.y + 2.0f}, 40.0f, Fade(theme::ink, 0.8f));
        draw::iconShaded(res, "shield", c, 38.0f, theme::lighten(theme::block, 0.3f), theme::darken(theme::block, 0.3f));
        draw::textShadowed(res, FontRole::Label, std::to_string(frame.block), Vector2{c.x, c.y - 2.0f}, WHITE);
    }
    draw::textShadowed(res, FontRole::Label, frame.name, Vector2{bar.x + bar.width / 2.0f, bar.y + 30.0f}, theme::text);
}

void CombatantView::drawStatuses(const ResourceCache& res, const CombatantFrame& frame) const {
    for (std::size_t i = 0; i < frame.statuses.size(); ++i) {
        const app::Rect badge = statusBadge(frame.box, i, frame.statuses.size());
        const Color color = theme::status(frame.statuses[i].type);
        DrawRectangleRounded(draw::rl(badge), 0.35f, 6, theme::ink);
        draw::gradientRounded(app::Rect{badge.x + 1.5f, badge.y + 1.5f, badge.width - 3.0f, badge.height - 3.0f}, 6.0f,
                              theme::darken(color, 0.55f), theme::darken(color, 0.8f));
        draw::roundedOutline(badge, 7.0f, 1.5f, color);
        draw::icon(res, icons::status(frame.statuses[i].type), Vector2{badge.x + badge.width / 2.0f - 2.0f, badge.y + badge.height / 2.0f - 2.0f},
                   22.0f, theme::lighten(color, 0.25f));
        draw::textShadowed(res, FontRole::Label, std::to_string(frame.statuses[i].stacks),
                           Vector2{badge.x + badge.width - 6.0f, badge.y + badge.height - 8.0f}, WHITE);
    }
}

std::string HeroView::artName(const ResourceCache& /*res*/) const { return art::kHero; }

std::string HeroView::iconName(const ResourceCache& /*res*/) const { return icons::kHero; }

void EnemyView::setEnraged(bool enraged) {
    if (enraged && !enraged_) {
        flash();  // the phase-2 picture appears out of a white flash
    }
    enraged_ = enraged;
}

std::string EnemyView::artName(const ResourceCache& res) const { return art::enemy(res, id_, enraged_); }

std::string EnemyView::iconName(const ResourceCache& res) const { return icons::enemy(res, id_); }

Color EnemyView::bodyColor() const {
    if (tier_ == Tier::Boss) {
        return enraged_ ? Color{226, 70, 60, 255} : Color{170, 90, 190, 255};
    }
    if (tier_ == Tier::Elite) {
        return Color{130, 124, 190, 255};
    }
    // Body colour by content id (presentation metadata); unknown ids get a stable colour from a hash.
    static const std::map<std::string, Color> kById{
        {"slime_small", Color{122, 204, 112, 255}},
        {"cultist", Color{150, 126, 214, 255}},
        {"goblin_scout", Color{170, 186, 92, 255}},
        {"poison_mage", Color{92, 196, 168, 255}},
    };
    if (const auto it = kById.find(id_); it != kById.end()) {
        return it->second;
    }
    static constexpr std::array<Color, 4> kPalette{{{196, 150, 96, 255},
                                                    {96, 178, 170, 255},
                                                    {190, 120, 150, 255},
                                                    {170, 170, 100, 255}}};
    unsigned hash = 2166136261u;
    for (const char c : id_) {
        hash = (hash ^ static_cast<unsigned char>(c)) * 16777619u;
    }
    return kPalette[hash % kPalette.size()];
}

float EnemyView::figureSize() const {
    // Drawn height by content id (presentation metadata, after the art bible's size scale: slime smallest, boss
    // tallest). The boss rises a little above its slot, under the raised intent (BattleHUDRenderer::intentBox).
    static const std::map<std::string, float> kById{
        {"slime_small", 150.0f}, {"goblin_scout", 172.0f}, {"cultist", 205.0f}, {"poison_mage", 210.0f},
    };
    if (const auto it = kById.find(id_); it != kById.end()) {
        return it->second;
    }
    switch (tier_) {
        case Tier::Boss:
            return 250.0f;
        case Tier::Elite:
            return 230.0f;
        case Tier::Normal:
            break;
    }
    return 180.0f;
}

void EnemyView::drawAura(const CombatantFrame& frame, Vector2 center) const {
    if (tier_ == Tier::Normal) {
        return;
    }
    const float pulse = 0.5f + 0.5f * std::sin(frame.time * (enraged_ ? 6.0f : 2.0f));
    const Color color = enraged_ ? theme::bad : (tier_ == Tier::Boss ? theme::accent : Color{120, 130, 200, 255});
    const float strength = enraged_ ? 0.42f : 0.2f;
    draw::radialGlow(center, figureSize() * (0.7f + 0.08f * pulse), Fade(color, (strength + 0.1f * pulse) * frame.alpha));
    if (enraged_) {
        for (int i = 0; i < 3; ++i) {
            const float grow = std::fmod(frame.time * 0.7f + static_cast<float>(i) / 3.0f, 1.0f);
            DrawRing(center, figureSize() * (0.45f + 0.4f * grow), figureSize() * (0.45f + 0.4f * grow) + 3.0f, 0.0f, 360.0f,
                     48, Fade(theme::bad, (1.0f - grow) * 0.5f * frame.alpha));
        }
    }
}

}  // namespace game::ui
