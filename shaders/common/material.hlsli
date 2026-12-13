// Reads a material from the renderer's material table: its colour, and the opacity that cut-out and see-through
// surfaces test and blend with.

#ifndef MATERIAL_HLSLI
#define MATERIAL_HLSLI

#include "common/shared_types.hlsli"

MaterialData LoadMaterial(uint tableIndex, uint materialIndex)
{
    StructuredBuffer<MaterialData> table = ResourceDescriptorHeap[tableIndex];
    return table[materialIndex];
}

float4 MaterialAlbedo(MaterialData material, SamplerState albedoSampler, float2 uv)
{
    Texture2D<float4> albedoTexture = ResourceDescriptorHeap[material.albedoIndex];
    return albedoTexture.Sample(albedoSampler, uv) * material.baseColor;
}

float OpacityMapAlpha(MaterialData material, SamplerState opacitySampler, float2 uv)
{
    Texture2D<float4> opacityTexture = ResourceDescriptorHeap[material.opacityMapIndex];
    return opacityTexture.Sample(opacitySampler, uv).r;
}

#endif // MATERIAL_HLSLI
