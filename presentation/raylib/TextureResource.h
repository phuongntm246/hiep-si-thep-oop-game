#pragma once

#include <raylib.h>

#include <filesystem>

namespace game::ui {

// RAII, move-only owner of one GPU texture (icons). Loads through readFileBytes + LoadImageFromMemory so
// non-ASCII install paths work; mipmapped + trilinear so an icon stays smooth at any drawn size.
class TextureResource final {
public:
    explicit TextureResource(const std::filesystem::path& png);  // throws std::runtime_error
    ~TextureResource();
    TextureResource(TextureResource&& other) noexcept;
    TextureResource& operator=(TextureResource&& other) noexcept;
    TextureResource(const TextureResource&) = delete;
    TextureResource& operator=(const TextureResource&) = delete;

    const Texture2D& get() const noexcept { return texture_; }

private:
    void release() noexcept;

    Texture2D texture_{};
    bool owns_ = false;
};

}  // namespace game::ui
