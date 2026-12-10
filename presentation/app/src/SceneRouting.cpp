#include "game/app/SceneRouting.h"

namespace game::app {

SceneId sceneForNode(core::NodeType type) {
    switch (type) {
        case core::NodeType::NormalCombat:
        case core::NodeType::EliteCombat:
        case core::NodeType::Boss: return SceneId::Battle;
        case core::NodeType::RestSite: return SceneId::RestSite;
        case core::NodeType::Shop: return SceneId::Shop;
        case core::NodeType::EventTreasure: return SceneId::Event;
    }
    return SceneId::Map;
}

}  // namespace game::app
