// Reads a material from the renderer's material table: its colour, the opacity that cut-out and see-through surfaces
// test and blend with, and how metallic, rough, shadowed in its creases and glowing it is.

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

float2 MaterialMetallicRoughness(MaterialData material, SamplerState mapSampler, float2 uv)
{
    Texture2D<float4> metallicTexture = ResourceDescriptorHeap[material.metallicMapIndex];
    const float4 metallicSample = metallicTexture.Sample(mapSampler, uv);
    if ((material.flags & kMaterialPackedMetallicRoughness) != 0)
    {
        return float2(metallicSample.b, metallicSample.g) * float2(material.metallic, material.roughness);
    }
    Texture2D<float4> roughnessTexture = ResourceDescriptorHeap[material.roughnessMapIndex];
    const float roughness = roughnessTexture.Sample(mapSampler, uv).r;
    return float2(metallicSample.r, roughness) * float2(material.metallic, material.roughness);
}

float MaterialOcclusion(MaterialData material, SamplerState mapSampler, float2 uv)
{
    Texture2D<float4> occlusionTexture = ResourceDescriptorHeap[material.occlusionMapIndex];
    return occlusionTexture.Sample(mapSampler, uv).r;
}

float3 MaterialEmissive(MaterialData material, SamplerState mapSampler, float2 uv)
{
    Texture2D<float4> emissiveTexture = ResourceDescriptorHeap[material.emissiveMapIndex];
    return emissiveTexture.Sample(mapSampler, uv).rgb * material.emissive;
}

#endif // MATERIAL_HLSLI
