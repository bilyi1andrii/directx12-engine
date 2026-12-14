// Lights a textured surface: ambient, the shadowed directional light, and the point and spot lights. Also built as a
// cut-out and a see-through variant.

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

float3 DiffuseAndSpecular(float3 N, float3 L, float3 V)
{
    const float ndotl = dot(N, L);
    if (ndotl <= 0.0f)
    {
        return 0.0f;
    }
    const float3 H = normalize(L + V);
    const float specular = pow(max(dot(N, H), 0.0f), g_frame.shininess);
    return ndotl + specular * g_frame.specularColor;
}

float3 DirectionalLight(float3 N, float3 V)
{
    return g_frame.directionalColor * g_frame.directionalStrength *
           DiffuseAndSpecular(N, -g_frame.directionalDirection, V);
}

float3 PointLight(PointLightData light, float3 N, float3 worldPosition, float3 V)
{
    float3 L;
    const float3 radiance = PointLightRadiance(light, worldPosition, L);
    return radiance * DiffuseAndSpecular(N, L, V);
}

float3 SpotLight(SpotLightData light, float3 N, float3 worldPosition, float3 V)
{
    float3 L;
    const float3 radiance = SpotLightRadiance(light, worldPosition, L);
    return radiance * DiffuseAndSpecular(N, L, V);
}

[RootSignature(GLOBAL_ROOT_SIGNATURE)]
float4 main(VSOutput input, bool isFrontFace : SV_IsFrontFace) : SV_Target
{
    const MaterialData material = LoadMaterial(g_frame.materialBufferIndex, g_draw.materialIndex);
    const float4 albedoSample = MaterialAlbedo(material, g_anisotropicWrap, input.uv);
    const float3 albedo = albedoSample.rgb;

#if defined(ALPHA_TEST) || defined(ALPHA_BLEND)
    const float alpha = albedoSample.a * OpacityMapAlpha(material, g_anisotropicWrap, input.uv);
#endif
#ifdef ALPHA_TEST
    clip(alpha - material.alphaCutoff); // drops pixel below cutoff
#endif

    const float3 meshN = normalize(input.normal);
    float3 N = meshN;
    if (g_frame.normalMapping != 0)
    {
        N = MaterialNormal(material, g_anisotropicWrap, input.uv, meshN, input.tangent);
    }
    const float faceSign = isFrontFace ? 1.0f : -1.0f; // back faces of two-sided surfaces
    N *= faceSign;
    const float3 V = normalize(g_frame.cameraPosition - input.worldPosition);

    float3 lighting = g_frame.ambientColor * g_frame.ambientStrength;
    lighting += DirectionalLight(N, V) *
                DirectionalShadow(g_shadow, g_shadowCompare, input.worldPosition, meshN * faceSign);
    for (uint i = 0; i < g_frame.pointLightCount; ++i)
    {
        lighting += PointLight(g_frame.pointLights[i], N, input.worldPosition, V);
    }
    for (uint j = 0; j < g_frame.spotLightCount; ++j)
    {
        lighting += SpotLight(g_frame.spotLights[j], N, input.worldPosition, V);
    }

#ifdef ALPHA_BLEND
    return float4(albedo * lighting, alpha);
#else
    return float4(albedo * lighting, 1.0f);
#endif
}
