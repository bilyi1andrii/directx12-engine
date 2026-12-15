#ifndef D3D12_ENGINE_RENDERERSETTINGS_H
#define D3D12_ENGINE_RENDERERSETTINGS_H

// Options the app and the debug UI change at runtime: how objects are drawn and lit, vsync, and how the HDR image is
// mapped to the screen. The renderer reads them once per frame, so they never change halfway through one.

#include <cstdint>

namespace render {
    enum class DrawPath : uint8_t {
        Instanced,
        NonInstanced,
    };

    enum class LightingModel : uint8_t {
        Pbr,
        BlinnPhong,
        Count,
    };

    enum class Tonemapper : uint8_t {
        None,
        Reinhard,
        Aces,
        Uncharted2,
        Count,
    };

    struct RendererSettings {
        DrawPath drawPath = DrawPath::Instanced;
        bool vsync = true;
        LightingModel lightingModel = LightingModel::Pbr;
        bool normalMapping = true;
        Tonemapper tonemapper = Tonemapper::Aces;
        float exposureEv = 0.0f;
    };
} // namespace render

#endif // D3D12_ENGINE_RENDERERSETTINGS_H
