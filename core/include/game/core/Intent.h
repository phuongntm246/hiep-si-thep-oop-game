#pragma once

#include <vector>

#include "game/core/Types.h"

namespace game::core {

// One status an enemy move will grant (display data).
class StatusGrant final {
public:
    StatusGrant(StatusType type, int stacks, bool onSelf) noexcept : type_(type), stacks_(stacks), onSelf_(onSelf) {}
    StatusType type() const noexcept { return type_; }
    int stacks() const noexcept { return stacks_; }
    bool onSelf() const noexcept { return onSelf_; }

private:
    StatusType type_;
    int stacks_;
    bool onSelf_;
};

// Value object: what the HUD shows about an enemy's next move. Built by the move's effects.
class Intent final {
public:
    explicit Intent(IntentType type = IntentType::Unknown) noexcept : type_(type) {}

    void addAttack(int baseDamage, int hits);
    void addBlock(int amount);
    void addStatus(StatusGrant grant);

    IntentType type() const noexcept { return type_; }
    bool hasAttack() const noexcept { return hits_ > 0; }
    int baseDamage() const noexcept { return baseDamage_; }
    int hits() const noexcept { return hits_; }
    int block() const noexcept { return block_; }
    const std::vector<StatusGrant>& statuses() const noexcept { return statuses_; }

private:
    IntentType type_;
    int baseDamage_ = 0;
    int hits_ = 0;
    int block_ = 0;
    std::vector<StatusGrant> statuses_;
};

}  // namespace game::core
