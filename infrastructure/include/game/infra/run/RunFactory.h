#pragma once

#include <cstdint>
#include <memory>
#include <vector>

#include "game/core/run/IContentCatalog.h"
#include "game/core/run/IItemFactories.h"
#include "game/core/run/RunSession.h"
#include "game/core/run/RunSnapshot.h"
#include "game/core/run/StageNode.h"

namespace game::infra {

// Owner of one run: the StageNodes and the RunSession that borrows them. The session is declared last so
// it is destroyed first (it never outlives the nodes it points to). Move-only.
class RunBundle final {
public:
    RunBundle(std::vector<std::unique_ptr<core::StageNode>> stages, std::unique_ptr<core::RunSession> session);
    RunBundle(RunBundle&&) noexcept = default;
    RunBundle& operator=(RunBundle&& other) noexcept;  // drops the old session before its nodes
    ~RunBundle() = default;

    core::RunSession& session() noexcept { return *session_; }
    const core::RunSession& session() const noexcept { return *session_; }

private:
    std::vector<std::unique_ptr<core::StageNode>> stages_;  // composition
    std::unique_ptr<core::RunSession> session_;             // composition
};

// Factory Method for StageNodes: one node per stages.json entry, in index order.
class StageFactory final {
public:
    explicit StageFactory(const core::IContentCatalog& catalog) noexcept : catalog_(catalog) {}
    std::vector<std::unique_ptr<core::StageNode>> createMap() const;

private:
    const core::IContentCatalog& catalog_;
};

// Assembles runs (UC01): a fresh run from config.json, or a saved one from a snapshot.
class RunFactory final {
public:
    RunFactory(const core::IContentCatalog& catalog, const core::ICardFactory& cards, const core::IRelicFactory& relics,
               const core::IPotionFactory& potions, const StageFactory& stages) noexcept
        : catalog_(catalog), cards_(cards), relics_(relics), potions_(potions), stages_(stages) {}

    // Stage 1, the configured player and starting deck/relics/potions. Caller passes e.g. std::random_device{}().
    RunBundle newRun(std::uint32_t seed) const;
    // Player, cards (with upgrade flags, same order), relics and potions (same slots) rebuilt by id; earlier nodes
    // completed.
    // Throws std::out_of_range for unknown ids, std::invalid_argument for a snapshot the config cannot hold.
    RunBundle restore(const core::RunSnapshot& snapshot) const;

private:
    RunBundle assemble(std::unique_ptr<core::Player> player, std::uint32_t seed, int currentStage,
                       core::RunStats stats) const;
    void addRelic(core::Player& player, const std::string& id) const;
    void addPotion(core::Player& player, const std::string& id) const;

    const core::IContentCatalog& catalog_;
    const core::ICardFactory& cards_;
    const core::IRelicFactory& relics_;
    const core::IPotionFactory& potions_;
    const StageFactory& stages_;
};

}  // namespace game::infra
