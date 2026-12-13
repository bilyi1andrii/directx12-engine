#include "render/passes/TonemapPass.h"

#include <array>
#include <optional>

#include "rhi/CommandContext.h"
#include "rhi/SwapChain.h"

#include "common/root_signature.hlsli"
#include "common/shared_types.hlsli"

namespace render {
    TonemapPass::TonemapPass(rhi::PipelineCache &pipelines) : m_pipelines(pipelines) {
        constexpr std::array kBackBufferTargets{rhi::SwapChain::kRtvFormat};
        m_pipeline = pipelines.Get({
            .vertexShader = L"vs_fullscreen.cso",
            .pixelShader = L"ps_tonemap.cso",
            .inputLayout = {},
            .cull = rhi::CullMode::None,
            .renderTargetFormats = kBackBufferTargets,
            .depthFormat = DXGI_FORMAT_UNKNOWN,
            .name = L"Tonemap PSO",
        });
    }

    void TonemapPass::AddTo(FrameGraph &graph, FgTexture sceneColor, FgTexture target, uint32_t targetView) const {
        graph.AddPass(
            "Tonemap",
            [&](PassBuilder &builder) {
                builder.Read(sceneColor);
                builder.WriteColor(target, std::nullopt, targetView);
            },
            [this, sceneColor](PassContext &context) {
                rhi::CommandContext &commands = context.Commands();
                commands.SetPipelineState(m_pipelines.Native(m_pipeline));
                commands.SetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
                commands.SetGraphicsRootConstants(
                    gpu::kRootDrawConstants, gpu::TonemapConstants{.sceneColorIndex = context.ShaderIndex(sceneColor)});
                commands.Draw(3);
            });
    }
} // namespace render
