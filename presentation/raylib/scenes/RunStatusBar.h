#pragma once

namespace game::core {
class RunSession;
}

namespace game::ui {

class ResourceCache;

// Top bar shared by Map / Rest / Shop / Event: HP, gold, stage, relics and potions (read-only view of the run).
void drawRunStatusBar(const ResourceCache& res, const core::RunSession& session);

}  // namespace game::ui
