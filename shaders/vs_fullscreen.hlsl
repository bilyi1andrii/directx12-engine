// One triangle that covers the whole screen, built from the vertex index alone (no vertex buffer), for passes that
// work on every pixel.

#include "common/root_signature.hlsli"

static const float2 kPositions[3] = {
    float2(-1.0f, -1.0f),
    float2(-1.0f,  3.0f),
    float2( 3.0f, -1.0f),
};

[RootSignature(GLOBAL_ROOT_SIGNATURE)]
float4 main(uint vertexId : SV_VertexID) : SV_Position
{
    return float4(kPositions[vertexId], 0.0f, 1.0f);
}
