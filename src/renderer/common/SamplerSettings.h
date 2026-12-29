// common/SamplerSettings.h (público)
#pragma once
#include <compare>
enum class Filter { Nearest, Linear };
enum class AddressMode { Repeat, MirroredRepeat, ClampToEdge };

struct SamplerSettings {
    Filter filter = Filter::Linear;
    AddressMode address = AddressMode::ClampToEdge;
    auto operator<=>(const SamplerSettings&) const = default;
};

