#ifndef D3D12_ENGINE_SCENECOLORFORMAT_H
#define D3D12_ENGINE_SCENECOLORFORMAT_H

// The format the scene is lit into before tonemapping. Half floats keep light brighter than 1, so the tonemapper can
// compress it instead of the target clipping it.

#include "rhi/RhiCommon.h"

namespace render {
    inline constexpr DXGI_FORMAT kSceneColorFormat = DXGI_FORMAT_R16G16B16A16_FLOAT;
} // namespace render

#endif // D3D12_ENGINE_SCENECOLORFORMAT_H
