#include "render/passes/SkyPass.h"

#include <array>
#include <optional>

#include "render/FrameInputs.h"
#include "render/SceneColorFormat.h"
#include "rhi/CommandContext.h"
#include "rhi/DepthFormat.h"

#include "common/root_signature.hlsli"
#include "common/shared_types.hlsli"

namespace render {
    SkyPass::SkyPass(rhi::PipelineCache &pipelines) : m_pipelines(pipelines) {
        constexpr std::array kSceneColorTargets{kSceneColorFormat};
        m_pipeline = pipelines.Get({
            .vertexShader = L"vs_fullscreen.cso",
            .pixelShader = L"ps_sky.cso",
            .inputLayout = {},
            .cull = rhi::CullMode::None,
            .depth = rhi::DepthMode::TestOnly,
            .renderTargetFormats = kSceneColorTargets,
            .depthFormat = rhi::kDepthFormat,
            .name = L"Sky PSO",
        });
    }

    void SkyPass::AddTo(FrameGraph &graph, FgTexture sceneColor, FgTexture sceneDepth) const {
        graph.AddPass(
            "Sky",
            [&](PassBuilder &builder) {
                builder.WriteColor(sceneColor, std::nullopt);
                builder.WriteDepth(sceneDepth, std::nullopt);
            },
            [this](PassContext &context) {
                rhi::CommandContext &commands = context.Commands();
                commands.SetPipelineState(m_pipelines.Native(m_pipeline));
                commands.SetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
                commands.SetGraphicsRootConstants(gpu::kRootDrawConstants,
                                                  gpu::SkyConstants{.skyIndex = context.Inputs().skyIndex});
                commands.Draw(3);
            });
    }
} // namespace render
