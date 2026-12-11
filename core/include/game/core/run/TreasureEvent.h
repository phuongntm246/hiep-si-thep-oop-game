#pragma once

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "game/core/run/IItemFactories.h"
#include "game/core/run/ItemDefinitions.h"
#include "game/core/run/RunSession.h"

namespace game::core {

class TreasureEvent;

// Strategy/Polymorphism: one choice of an event; the event applies it without knowing which kind it is.
// apply is private (NVI + friend): only TreasureEvent::choose can run it, so its take-one-only rule holds.
class IEventOption {
public:
    virtual ~IEventOption() = default;
    virtual std::string label() const = 0;        // button text, e.g. "Nhận 50 Vàng"
    virtual std::string description() const = 0;  // detail text (relic effect); may be empty

private:
    friend class TreasureEvent;
    virtual void apply(RunSession& session) const = 0;
};

class GoldOption final : public IEventOption {
public:
    explicit GoldOption(int amount);  // amount >= 0
    int amount() const noexcept { return amount_; }
    std::string label() const override;
    std::string description() const override { return {}; }

private:
    void apply(RunSession& session) const override;

    int amount_;
};

class RelicOption final : public IEventOption {
public:
    RelicOption(const RelicDefinition& relic, const IRelicFactory& factory);  // both outlive the option
    const std::string& relicId() const noexcept { return relic_.id(); }
    std::string label() const override;
    std::string description() const override { return relic_.description(); }

private:
    void apply(RunSession& session) const override;

    const RelicDefinition& relic_;
    const IRelicFactory& factory_;
};

// A treasure event (UC08 stage 3): the options are revealed up front and exactly one can be taken.
class TreasureEvent final {
public:
    explicit TreasureEvent(std::vector<std::unique_ptr<IEventOption>> options);  // composition; non-null

    const std::vector<std::unique_ptr<IEventOption>>& options() const noexcept { return options_; }
    bool choose(RunSession& session, std::size_t index);  // false if already chosen or index out of range
    bool isDone() const noexcept { return chosen_.has_value(); }
    std::optional<std::size_t> chosenIndex() const noexcept { return chosen_; }

private:
    std::vector<std::unique_ptr<IEventOption>> options_;
    std::optional<std::size_t> chosen_;
};

}  // namespace game::core
