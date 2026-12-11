#pragma once

#include <optional>
#include <stdexcept>
#include <string>

#include "game/core/run/RunSession.h"
#include "game/infra/run/RunFactory.h"

namespace game::infra {

// A save could not be written (disk full, no permission, ...).
class SaveError final : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

enum class SaveStatus { Missing, Corrupt, Valid };

// Result of ISaveRepository::probe(): returned by value, so probing stays a pure query (no hidden mutable state).
struct SaveProbe {
    SaveStatus status;
    std::string reason;  // why the save is Missing/Corrupt; empty when Valid
};

// DIP: the persistence port of a run. The app layer (StageFlow, MainMenuController) depends on this abstraction;
// SaveManager (save.json) is the production implementation, tests substitute in-memory fakes.
class ISaveRepository {
public:
    virtual ~ISaveRepository() = default;

    virtual SaveProbe probe() const = 0;                          // full validation; never throws for bad content
    virtual void save(const core::RunSession& session) const = 0;  // throws SaveError
    virtual std::optional<RunBundle> load(const RunFactory& runs) const = 0;  // nullopt unless probe() is Valid
    virtual void erase() const = 0;                               // throws SaveError; no-op if nothing is saved
};

}  // namespace game::infra
