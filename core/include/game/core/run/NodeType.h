#pragma once

namespace game::core {

// The six map node kinds of spec §4.1.
enum class NodeType { NormalCombat, EventTreasure, RestSite, Shop, EliteCombat, Boss };

// How the map shows a node relative to the run's current stage (UC02).
enum class NodeState { Completed, Available, Locked };

constexpr bool isCombat(NodeType type) noexcept {
    return type == NodeType::NormalCombat || type == NodeType::EliteCombat || type == NodeType::Boss;
}

}  // namespace game::core
