#include "TextureResource.h"

#include "FileBytes.h"

#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace game::ui {

TextureResource::TextureResource(const std::filesystem::path& file, Fill fill, Sampling sampling) {
    const std::vector<unsigned char> bytes = readFileBytes(file);
    const std::string type = file.extension().string();
    Image image = LoadImageFromMemory(type.c_str(), bytes.data(), static_cast<int>(bytes.size()));
    if (image.data == nullptr) {
        throw std::runtime_error("cannot decode image " + file.filename().string());
    }
    if (fill == Fill::Silhouette) {
        ImageFormat(&image, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
        ImageColorBrightness(&image, 255);  // every channel saturates to white; alpha is kept
    }
    texture_ = LoadTextureFromImage(image);
    UnloadImage(image);
    if (texture_.id == 0) {
        throw std::runtime_error("cannot upload texture " + file.filename().string());
    }
    owns_ = true;
    if (sampling == Sampling::OneToOne) {
        SetTextureFilter(texture_, TEXTURE_FILTER_BILINEAR);
        return;
    }
    GenTextureMipmaps(&texture_);
    SetTextureFilter(texture_, TEXTURE_FILTER_TRILINEAR);
}

TextureResource::~TextureResource() { release(); }

TextureResource::TextureResource(TextureResource&& other) noexcept
    : texture_(other.texture_), owns_(std::exchange(other.owns_, false)) {}

TextureResource& TextureResource::operator=(TextureResource&& other) noexcept {
    if (this != &other) {
        release();
        texture_ = other.texture_;
        owns_ = std::exchange(other.owns_, false);
    }
    return *this;
}

void TextureResource::release() noexcept {
    if (owns_) {
        UnloadTexture(texture_);
        owns_ = false;
    }
}

}  // namespace game::ui
