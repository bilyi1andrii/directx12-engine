#ifndef D3D12_ENGINE_MATERIAL_H
#define D3D12_ENGINE_MATERIAL_H

// A material: how a surface looks when it is drawn. It names the surface's texture and colour, whether lights shade
// it, whether its back faces show, and whether it is solid, cut out or see-through. The renderer keeps each material
// once and hands out a handle to it.

#include <array>
#include <cstdint>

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

        bool operator==(const MaterialInfo &) const = default;
    };
} // namespace render

#endif // D3D12_ENGINE_MATERIAL_H