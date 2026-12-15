#ifndef D3D12_ENGINE_MATERIAL_H
#define D3D12_ENGINE_MATERIAL_H

// A material: how a surface looks when it is drawn. It names the surface's texture and colour, how metallic, rough
// and glowing it is, whether lights shade it, whether its back faces show, and whether it is solid, cut out or
// see-through. The renderer keeps each material once and hands out a handle to it.

#include <array>
#include <cstdint>
#include <optional>

#include "renderdata/Handles.h"
#include "renderdata/MaterialDesc.h"

namespace render {
    enum class Shading : uint8_t {
        Lit,
        Unlit,
        Count,
    };

    struct MaterialInfo {
        TextureHandle albedo;
        Shading shading = Shading::Lit;
        bool doubleSided = false;
        std::array<float, 4> baseColor{1.0f, 1.0f, 1.0f, 1.0f}; // linear, alpha = opacity

        AlphaMode alphaMode = AlphaMode::Opaque;
        float alphaCutoff = 0.5f;

        TextureHandle opacityMap;

        float metallic = 0.0f;
        float roughness = 0.5f;
        std::array<float, 3> emissive{0.0f, 0.0f, 0.0f}; // linear
        std::optional<TextureHandle> metallicMap;
        std::optional<TextureHandle> roughnessMap;
        bool packedMetallicRoughness = false;
        std::optional<TextureHandle> occlusionMap;
        std::optional<TextureHandle> emissiveMap;
        std::optional<TextureHandle> normalMap;

        bool operator==(const MaterialInfo &) const = default;
    };
} // namespace render

#endif // D3D12_ENGINE_MATERIAL_H
