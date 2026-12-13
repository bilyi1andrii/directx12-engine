// Maps the HDR scene colour to the back buffer: scales it by the exposure, compresses it into 0..1 with the chosen
// curve (or only clamps it), and the back buffer's sRGB view encodes it on write.

#include "common/root_signature.hlsli"
#include "common/shared_types.hlsli"

ConstantBuffer<TonemapConstants> g_tonemap : register(b0);

static const float3x3 kAcesInput = float3x3(
    0.59719f, 0.35458f, 0.04823f,
    0.07600f, 0.90834f, 0.01566f,
    0.02840f, 0.13383f, 0.83777f);

static const float3x3 kAcesOutput = float3x3(
     1.60475f, -0.53108f, -0.07367f,
    -0.10208f,  1.10813f, -0.00605f,
    -0.00327f, -0.07276f,  1.07602f);

float3 Reinhard(float3 color)
{
    return color / (1.0f + color);
}

float3 RrtAndOdtFit(float3 v)
{
    const float3 a = v * (v + 0.0245786f) - 0.000090537f;
    const float3 b = v * (0.983729f * v + 0.4329510f) + 0.238081f;
    return a / b;
}

float3 AcesFitted(float3 color)
{
    color = mul(kAcesInput, color);
    color = RrtAndOdtFit(color);
    return mul(kAcesOutput, color);
}

float3 Uncharted2Curve(float3 x)
{
    const float a = 0.15f;
    const float b = 0.50f;
    const float c = 0.10f;
    const float d = 0.20f;
    const float e = 0.02f;
    const float f = 0.30f;
    return (x * (a * x + c * b) + d * e) / (x * (a * x + b) + d * f) - e / f;
}

float3 Uncharted2(float3 color)
{
    const float white = 11.2f;
    return Uncharted2Curve(color) / Uncharted2Curve(white.xxx);
}

[RootSignature(GLOBAL_ROOT_SIGNATURE)]
float4 main(float4 position : SV_Position) : SV_Target
{
    Texture2D<float4> sceneColor = ResourceDescriptorHeap[g_tonemap.sceneColorIndex];
    float3 color = sceneColor.Load(int3(position.xy, 0)).rgb * g_tonemap.exposure;

    switch (g_tonemap.tonemapper)
    {
    case kTonemapReinhard:
        color = Reinhard(color);
        break;
    case kTonemapAces:
        color = AcesFitted(color);
        break;
    case kTonemapUncharted2:
        color = Uncharted2(color);
        break;
    default:
        break;
    }
    return float4(saturate(color), 1.0f);
}
