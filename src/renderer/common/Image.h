#pragma once

#include <span>

// público, sin Vulkan
enum class ImageUse : uint32_t {
    Sampled = 1 << 0,   // leerla en un shader
    CopySrc = 1 << 1,
    CopyDst = 1 << 2,
    Storage = 1 << 3,   // leer/escribir desde un shader
};
constexpr ImageUse operator|(ImageUse a, ImageUse b) {
    return static_cast<ImageUse>(static_cast<uint32_t>(a) | static_cast<uint32_t>(b));
}
constexpr bool has(ImageUse set, ImageUse flag) {
    return static_cast<uint32_t>(set) & static_cast<uint32_t>(flag);
}
struct ImageData {
    std::span<std::byte> pixels;
    int width = 0;
    int height = 0;
    int channels = 4;      // 1, 2 o 4
    ImageUse use = ImageUse::Sampled;
};
enum class ImageState { Undefined, TransferSrc, TransferDst, ShaderRead, ColorAttachment, DepthAttachment,Storage };
// en ImageData
