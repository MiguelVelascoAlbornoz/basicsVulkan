//
// Created by migue on 28/12/2026.
//

#ifndef BASICSVULKAN_RENDERTARGETSETTING_H
#define BASICSVULKAN_RENDERTARGETSETTING_H

#pragma once
#include <cstdint>

enum class ColorFormat { RGBA8, RGBA8_SRGB, RGBA16F };
enum class MsaaSamples { X1, X2, X4, X8 };

struct RenderTargetSettings {
    uint32_t width = 0;
    uint32_t height = 0;
    ColorFormat colorFormat = ColorFormat::RGBA8;
    MsaaSamples samples = MsaaSamples::X1;
    bool depth = true;
    bool sampledDepth = false;   // con MSAA se lee con sampler2DMS
};
#endif //BASICSVULKAN_RENDERTARGETSETTING_H
