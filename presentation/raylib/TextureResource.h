#pragma once

#include <raylib.h>

#include <filesystem>

namespace game::ui {

// RAII, move-only owner of one GPU texture (icons, painted art). Loads through readFileBytes +
// LoadImageFromMemory so non-ASCII install paths work; mipmapped + trilinear so it stays smooth at any drawn size.
class TextureResource final {
public:
    // Picture = the PNG as it is; Silhouette = the same shape in flat white (same alpha), drawn faded on top of
    // the picture for a hit flash without a shader.
    enum class Fill { Picture, Silhouette };

    explicit TextureResource(const std::filesystem::path& png, Fill fill = Fill::Picture);  // throws std::runtime_error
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
