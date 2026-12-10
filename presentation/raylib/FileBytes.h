#pragma once

#include <filesystem>
#include <vector>

namespace game::ui {

// Reads a whole file through std::filesystem::path (wide on Windows), because raylib's own loaders use
// narrow fopen and break on non-ASCII install paths. Throws std::runtime_error naming the file.
std::vector<unsigned char> readFileBytes(const std::filesystem::path& file);

// Writes bytes the same way (screenshots). Throws std::runtime_error.
void writeFileBytes(const std::filesystem::path& file, const unsigned char* data, std::size_t size);

}  // namespace game::ui
