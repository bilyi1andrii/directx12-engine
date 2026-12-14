// Looks up the sky cubemap by the direction from the camera through the pixel.
// Moving the camera does not change that direction, so the sky never comes closer.

#include "common/root_signature.hlsli"
#include "common/shared_types.hlsli"

ConstantBuffer<SkyConstants> g_sky : register(b0);
ConstantBuffer<FrameConstants> g_frame : register(b1);
SamplerState g_anisotropicWrap : register(s0);

[RootSignature(GLOBAL_ROOT_SIGNATURE)]
float4 main(float4 position : SV_Position, float2 ndc : TEXCOORD0) : SV_Target
{
    const float3 viewDirection =
        float3(ndc.x / g_frame.projection[0][0], ndc.y / g_frame.projection[1][1], 1.0f);
    const float3 worldDirection = mul((float3x3)g_frame.view, viewDirection);

    TextureCube<float4> sky = ResourceDescriptorHeap[g_sky.skyIndex];
    return float4(sky.Sample(g_anisotropicWrap, worldDirection).rgb, 1.0f);
}
