#pragma once

#include <raylib.h>

#include <filesystem>

namespace game::ui {

// RAII, move-only owner of one GPU texture (icons, painted art, backdrop layers). Loads through readFileBytes +
// LoadImageFromMemory so non-ASCII install paths work. Scaled textures are mipmapped + trilinear so they stay smooth
// at any drawn size; OneToOne ones (drawn at their own pixel size) skip the mip chain, a third less GPU memory.
class TextureResource final {
public:
    // Picture = the image as it is; Silhouette = the same shape in flat white (same alpha), drawn faded on top of
    // the picture for a hit flash without a shader.
    enum class Fill { Picture, Silhouette };
    enum class Sampling { Scaled, OneToOne };

    // `file` is a .png or .jpg (the extension picks the decoder). Throws std::runtime_error.
    explicit TextureResource(const std::filesystem::path& file, Fill fill = Fill::Picture,
                             Sampling sampling = Sampling::Scaled);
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
