#ifndef D3D12_ENGINE_DRAWCONSTANTPACKING_H
#define D3D12_ENGINE_DRAWCONSTANTPACKING_H

// Where a draw's values sit in the per-draw constants the mesh shaders read.

#include <cstddef>
#include <cstdint>

#include "common/root_signature.hlsli"
#include "common/shared_types.hlsli"

namespace render {
    static_assert(sizeof(gpu::DrawConstants) <= gpu::kDrawConstantCount * sizeof(uint32_t),
                  "DrawConstants must fit in the root constants of b0 (common/root_signature.hlsli)");
    // instanceOffset's slot in b0, non-instanced path rewrites it
    inline constexpr uint32_t kInstanceOffsetConstant = offsetof(gpu::DrawConstants, instanceOffset) / sizeof(uint32_t);
} // namespace render

#endif // D3D12_ENGINE_DRAWCONSTANTPACKING_H
