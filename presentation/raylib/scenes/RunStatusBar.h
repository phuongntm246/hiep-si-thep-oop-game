#pragma once

#include <game/app/Geometry.h>

namespace game::core {
class RunSession;
class IContentCatalog;
}  // namespace game::core

namespace game::ui {

class ResourceCache;

inline constexpr float kRunStatusBarHeight = 56.0f;

// Top bar shared by Map / Rest / Shop / Event: HP, gold, floor, potion slots and relics (read-only view of the
// run). Hovering a potion or relic shows its name and the description from the content catalog.
void drawRunStatusBar(const ResourceCache& res, const core::RunSession& session, const core::IContentCatalog& catalog,
                      app::Vec2 mouse);

}  // namespace game::ui
