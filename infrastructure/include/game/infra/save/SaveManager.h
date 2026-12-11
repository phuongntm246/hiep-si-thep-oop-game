#pragma once

#include <filesystem>
#include <optional>
#include <stdexcept>
#include <string>

#include "game/core/run/IContentCatalog.h"
#include "game/core/run/RunSession.h"
#include "game/core/run/RunSnapshot.h"
#include "game/infra/run/RunFactory.h"

namespace game::infra {

// A file could not be written (disk full, no permission, ...).
class SaveError final : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

enum class SaveStatus { Missing, Corrupt, Valid };

// Result of SaveManager::probe(): returned by value, so probing stays a pure query (no hidden mutable state).
struct SaveProbe {
    SaveStatus status;
    std::string reason;  // why the file is Missing/Corrupt; empty when Valid
};

// SRP: save.json I/O + format + validation only (F1.3.1). Dependency on RunSession: it is a parameter,
// never stored. Writes are atomic (temp file + rename), so a crash never leaves half a save.
class SaveManager final {
public:
    static constexpr int kFormatVersion = 1;

    SaveManager(std::filesystem::path file, const core::IContentCatalog& catalog);

    SaveProbe probe() const;                        // full validation (UC01 step 1); never throws for bad content
    void save(const core::RunSession& session) const;  // throws SaveError; std::logic_error if the run is over
    std::optional<RunBundle> load(const RunFactory& runs) const;  // nullopt unless the file is Valid
    std::optional<core::RunSnapshot> readSnapshot() const;        // parsed + validated content, nullopt otherwise
    void erase() const;                             // no-op if there is no file
    const std::filesystem::path& file() const noexcept { return file_; }

private:
    std::filesystem::path file_;
    std::optional<core::RunSnapshot> read(std::string& reason) const;  // reason set when nullopt is returned

    const core::IContentCatalog* catalog_;
};

}  // namespace game::infra
