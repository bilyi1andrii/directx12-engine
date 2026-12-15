// One triangle that covers the whole screen, built from the vertex index alone (no vertex buffer), for passes that
// work on every pixel. It lies on the far plane (depth 0 with reversed depth).

#include "common/root_signature.hlsli"

static const float2 kPositions[3] = {
    float2(-1.0f, -1.0f),
    float2(-1.0f,  3.0f),
    float2( 3.0f, -1.0f),
};

struct FullscreenOutput
{
    float4 position : SV_Position;
    float2 ndc      : TEXCOORD0;
};

[RootSignature(GLOBAL_ROOT_SIGNATURE)]
FullscreenOutput main(uint vertexId : SV_VertexID)
{
    FullscreenOutput output;
    output.ndc = kPositions[vertexId];
    output.position = float4(output.ndc, 0.0f, 1.0f);
    return output;
}
