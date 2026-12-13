// Maps the HDR scene colour to the back buffer: scales it by the exposure, then clamps it to 0..1,
// and the back buffer's sRGB view encodes it on write.

#include "common/root_signature.hlsli"
#include "common/shared_types.hlsli"

ConstantBuffer<TonemapConstants> g_tonemap : register(b0);

[RootSignature(GLOBAL_ROOT_SIGNATURE)]
float4 main(float4 position : SV_Position) : SV_Target
{
    Texture2D<float4> sceneColor = ResourceDescriptorHeap[g_tonemap.sceneColorIndex];
    const float3 color = sceneColor.Load(int3(position.xy, 0)).rgb * g_tonemap.exposure;
    return float4(saturate(color), 1.0f);
}
