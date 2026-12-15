#ifndef D3D12_ENGINE_VERTEX_H
#define D3D12_ENGINE_VERTEX_H

// The vertex every mesh uses. Its layout must match the shaders' vertex input and the renderer's input layout.

#include <DirectXMath.h>

namespace render {
    struct Vertex {
        DirectX::XMFLOAT3 position;
        DirectX::XMFLOAT2 uv;
        DirectX::XMFLOAT3 normal;
        DirectX::XMFLOAT4 tangent;
    };
    static_assert(sizeof(Vertex) == 48, "Vertex must match the input layout: 48 bytes, no padding");
} // namespace render

#endif // D3D12_ENGINE_VERTEX_H
