#pragma once

// Internal file helpers shared by the loaders and the save/settings stores.

#include <filesystem>
#include <optional>
#include <string>

namespace game::infra::io {

// Whole file as bytes; nullopt if it does not exist or cannot be opened.
std::optional<std::string> readTextFile(const std::filesystem::path& path);

// Writes `<path>.tmp`, then renames it over `path` (replacing it), so readers never see a partial file.
// Throws SaveError on failure (the temp file is removed).
void writeFileAtomically(const std::filesystem::path& path, const std::string& content);

}  // namespace game::infra::io
