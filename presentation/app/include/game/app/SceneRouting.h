#pragma once

#include "game/app/SceneId.h"
#include "game/core/run/NodeType.h"

namespace game::app {

// Normal/Elite/Boss -> Battle, RestSite -> RestSite, Shop -> Shop, EventTreasure -> Event.
SceneId sceneForNode(core::NodeType type);

}  // namespace game::app
