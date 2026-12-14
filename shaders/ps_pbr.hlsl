// Lights a textured surface by how metallic and rough it is, so highlights spread on rough surfaces and metals tint
// their reflections (the Cook-Torrance model). Adds the material's glow. Also built as a cut-out and a see-through
// variant.

#include "common/lighting.hlsli"
#include "common/material.hlsli"
#include "common/root_signature.hlsli"
#include "common/shared_types.hlsli"
#include "common/vs_output.hlsli"

ConstantBuffer<DrawConstants> g_draw : register(b0);
ConstantBuffer<FrameConstants> g_frame : register(b1);
ConstantBuffer<ShadowConstants> g_shadow : register(b2);
SamplerState g_anisotropicWrap : register(s0);
SamplerComparisonState g_shadowCompare : register(s2);

static const float kPi = 3.14159265f;
static const float kMinRoughness = 0.045f;
static const float kMinNdotV = 1e-4f;

struct Surface
{
    float3 N;
    float3 V;
    float3 albedo;
    float metallic;
    float roughness;
    float3 F0;
};

float DistributionGGX(float NdotH, float roughness)
{
    const float a = roughness * roughness;
    const float a2 = a * a;
    const float denominator = NdotH * NdotH * (a2 - 1.0f) + 1.0f;
    return a2 / (kPi * denominator * denominator);
}

float GeometrySchlickGGX(float cosine, float roughness)
{
    const float r = roughness + 1.0f;
    const float k = r * r / 8.0f;
    return cosine / (cosine * (1.0f - k) + k);
}

float3 FresnelSchlick(float cosTheta, float3 F0)
{
    return F0 + (1.0f - F0) * pow(1.0f - cosTheta, 5.0f);
}

float3 CookTorrance(Surface surface, float3 L, float3 radiance)
{
    const float NdotL = dot(surface.N, L);
    if (NdotL <= 0.0f)
    {
        return 0.0f;
    }
    const float NdotV = max(dot(surface.N, surface.V), kMinNdotV);
    const float3 H = normalize(surface.V + L);

    const float D = DistributionGGX(max(dot(surface.N, H), 0.0f), surface.roughness);
    const float G = GeometrySchlickGGX(NdotV, surface.roughness) * GeometrySchlickGGX(NdotL, surface.roughness);
    const float3 F = FresnelSchlick(max(dot(H, surface.V), 0.0f), surface.F0);
    const float3 specular = D * G * F / (4.0f * NdotV * NdotL);

    const float3 kD = (1.0f - F) * (1.0f - surface.metallic);
    const float3 diffuse = kD * surface.albedo / kPi;
    return (diffuse + specular) * radiance * NdotL;
}

[RootSignature(GLOBAL_ROOT_SIGNATURE)]
float4 main(VSOutput input, bool isFrontFace : SV_IsFrontFace) : SV_Target
{
    const MaterialData material = LoadMaterial(g_frame.materialBufferIndex, g_draw.materialIndex);
    const float4 albedoSample = MaterialAlbedo(material, g_anisotropicWrap, input.uv);

#if defined(ALPHA_TEST) || defined(ALPHA_BLEND)
    const float alpha = albedoSample.a * OpacityMapAlpha(material, g_anisotropicWrap, input.uv);
#endif
#ifdef ALPHA_TEST
    clip(alpha - material.alphaCutoff);
#endif

    const float2 metallicRoughness = MaterialMetallicRoughness(material, g_anisotropicWrap, input.uv);
    const float3 meshN = normalize(input.normal);
    float3 N = meshN;
    if (g_frame.normalMapping != 0)
    {
        N = MaterialNormal(material, g_anisotropicWrap, input.uv, meshN, input.tangent);
    }
    const float faceSign = isFrontFace ? 1.0f : -1.0f;
    Surface surface;
    surface.N = N * faceSign;
    surface.V = normalize(g_frame.cameraPosition - input.worldPosition);
    surface.albedo = albedoSample.rgb;
    surface.metallic = saturate(metallicRoughness.x);
    surface.roughness = clamp(metallicRoughness.y, kMinRoughness, 1.0f);
    surface.F0 = lerp(0.04f, surface.albedo, surface.metallic);

    const float occlusion = saturate(MaterialOcclusion(material, g_anisotropicWrap, input.uv));
    float3 color = g_frame.ambientColor * g_frame.ambientStrength * surface.albedo * occlusion;

    const float3 sunRadiance = g_frame.directionalColor * g_frame.directionalStrength;
    color += CookTorrance(surface, -g_frame.directionalDirection, sunRadiance) *
             DirectionalShadow(g_shadow, g_shadowCompare, input.worldPosition, meshN * faceSign);
    for (uint i = 0; i < g_frame.pointLightCount; ++i)
    {
        float3 L;
        const float3 radiance = PointLightRadiance(g_frame.pointLights[i], input.worldPosition, L);
        color += CookTorrance(surface, L, radiance);
    }
    for (uint j = 0; j < g_frame.spotLightCount; ++j)
    {
        float3 L;
        const float3 radiance = SpotLightRadiance(g_frame.spotLights[j], input.worldPosition, L);
        color += CookTorrance(surface, L, radiance);
    }

    color += MaterialEmissive(material, g_anisotropicWrap, input.uv);

#ifdef ALPHA_BLEND
    return float4(color, alpha);
#else
    return float4(color, 1.0f);
#endif
}
