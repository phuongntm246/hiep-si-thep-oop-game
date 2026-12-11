#pragma once

#include <filesystem>
#include <optional>
#include <string>

#include "game/core/run/IContentCatalog.h"
#include "game/core/run/RunSession.h"
#include "game/core/run/RunSnapshot.h"
#include "game/infra/run/RunFactory.h"
#include "game/infra/save/ISaveRepository.h"

namespace game::infra {

// SRP: save.json I/O + format + validation only (F1.3.1). Dependency on RunSession: it is a parameter,
// never stored. Writes are atomic (temp file + rename), so a crash never leaves half a save.
class SaveManager final : public ISaveRepository {
public:
    static constexpr int kFormatVersion = 1;

    SaveManager(std::filesystem::path file, const core::IContentCatalog& catalog);

    SaveProbe probe() const override;  // full validation (UC01 step 1); never throws for bad content
    void save(const core::RunSession& session) const override;  // throws SaveError; std::logic_error if run over
    std::optional<RunBundle> load(const RunFactory& runs) const override;  // nullopt unless the file is Valid
    std::optional<core::RunSnapshot> readSnapshot() const;  // parsed + validated content, nullopt otherwise
    void erase() const override;                             // no-op if there is no file
    const std::filesystem::path& file() const noexcept { return file_; }

private:
    std::filesystem::path file_;
    std::optional<core::RunSnapshot> read(std::string& reason) const;  // reason set when nullopt is returned

    const core::IContentCatalog* catalog_;
};

}  // namespace game::infra
