#pragma once

#include <filesystem>

namespace game::ui {

// Folder of the running executable (data/, assets/, save.json and settings.json live there).
// Implemented with the wide Win32 API in its own TU, which never includes raylib.h.
std::filesystem::path executableDirectory();

}  // namespace game::ui
