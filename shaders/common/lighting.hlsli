// The parts of lighting that every shading model shares: the directional light's shadow, and how much light a point
// or spot light sends to a surface after distance and cone.

#ifndef LIGHTING_HLSLI
#define LIGHTING_HLSLI

#include "common/shared_types.hlsli"

float DirectionalShadow(ShadowConstants shadow, SamplerComparisonState shadowCompare, float3 worldPosition, float3 N)
{
    // move along normal to fight acne
    const float4 clip = mul(float4(worldPosition + N * shadow.normalOffset, 1.0f), shadow.lightViewProjection);
    const float2 uv = clip.xy * float2(0.5f, -0.5f) + 0.5f; // clip space to UV, v points down
    if (any(uv < 0.0f) || any(uv > 1.0f))
    {
        return 1.0f;
    }

    Texture2D<float> shadowMap = ResourceDescriptorHeap[shadow.shadowMapIndex];
    float lit = 0.0f;
    // 3x3 taps, each a hardware-filtered compare (PCF)
    [unroll] for (int y = -1; y <= 1; ++y)
    {
        [unroll] for (int x = -1; x <= 1; ++x)
        {
            lit += shadowMap.SampleCmpLevelZero(shadowCompare, uv + float2(x, y) * shadow.texelSize, clip.z);
        }
    }
    return lit / 9.0f;
}

float Attenuation(float3 attenuation, float distanceToLight)
{
    const float denominator = attenuation.x + attenuation.y * distanceToLight +
                              attenuation.z * distanceToLight * distanceToLight;
    return 1.0f / max(denominator, 1e-4f);
}

float3 PointLightRadiance(PointLightData light, float3 worldPosition, out float3 L)
{
    const float3 toLight = light.position - worldPosition;
    const float distanceToLight = length(toLight);
    L = toLight / max(distanceToLight, 1e-6f);
    return Attenuation(light.attenuation, distanceToLight) * light.color * light.strength;
}

float3 SpotLightRadiance(SpotLightData light, float3 worldPosition, out float3 L)
{
    const float3 toLight = light.position - worldPosition;
    const float distanceToLight = length(toLight);
    L = toLight / max(distanceToLight, 1e-6f);

    const float theta = dot(light.direction, -L);
    // 0 outside outer cone, 1 inside inner
    const float cone = saturate((theta - light.outerCos) / (light.innerCos - light.outerCos));

    return Attenuation(light.attenuation, distanceToLight) * cone * light.color * light.strength;
}

#endif // LIGHTING_HLSLI
