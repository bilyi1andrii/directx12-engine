// Lets light through a cut-out shadow caster where its alpha is below the material's cutoff. It writes only depth,
// so the rest of the caster casts shadow as usual.

#include "common/material.hlsli"
#include "common/root_signature.hlsli"
#include "common/shared_types.hlsli"
#include "common/vs_output.hlsli"

ConstantBuffer<DrawConstants> g_draw : register(b0);
ConstantBuffer<FrameConstants> g_frame : register(b1);
SamplerState g_anisotropicWrap : register(s0);

[RootSignature(GLOBAL_ROOT_SIGNATURE)]
void main(VSOutput input)
{
    const MaterialData material = LoadMaterial(g_frame.materialBufferIndex, g_draw.materialIndex);
    const float alpha = MaterialAlbedo(material, g_anisotropicWrap, input.uv).a *
                        OpacityMapAlpha(material, g_anisotropicWrap, input.uv);
    clip(alpha - material.alphaCutoff);
}
