// Draws a surface in its material's colour, with no lighting.

#include "common/material.hlsli"
#include "common/root_signature.hlsli"
#include "common/shared_types.hlsli"
#include "common/vs_output.hlsli"

ConstantBuffer<DrawConstants> g_draw : register(b0);
ConstantBuffer<FrameConstants> g_frame : register(b1);
SamplerState g_anisotropicWrap : register(s0);

[RootSignature(GLOBAL_ROOT_SIGNATURE)]
float4 main(VSOutput input) : SV_Target
{
    const MaterialData material = LoadMaterial(g_frame.materialBufferIndex, g_draw.materialIndex);
    const float3 color = MaterialAlbedo(material, g_anisotropicWrap, input.uv).rgb;
    return float4(color, 1.0f);
}
