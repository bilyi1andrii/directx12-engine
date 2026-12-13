#include "render/passes/TonemapPass.h"

#include <array>
#include <cmath>
#include <optional>
#include <utility>

#include "render/FrameInputs.h"
#include "renderdata/RendererSettings.h"
#include "rhi/CommandContext.h"
#include "rhi/SwapChain.h"

#include "common/root_signature.hlsli"
#include "common/shared_types.hlsli"

namespace render {
    namespace {
        static_assert(std::to_underlying(Tonemapper::None) == gpu::kTonemapNone);
        static_assert(std::to_underlying(Tonemapper::Reinhard) == gpu::kTonemapReinhard);
        static_assert(std::to_underlying(Tonemapper::Aces) == gpu::kTonemapAces);
        static_assert(std::to_underlying(Tonemapper::Uncharted2) == gpu::kTonemapUncharted2);
        static_assert(std::to_underlying(Tonemapper::Count) == 4, "a new tonemapper needs its gpu::kTonemap value");
    } // namespace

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
                const FrameInputs &inputs = context.Inputs();
                rhi::CommandContext &commands = context.Commands();
                commands.SetPipelineState(m_pipelines.Native(m_pipeline));
                commands.SetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
                commands.SetGraphicsRootConstants(gpu::kRootDrawConstants,
                                                  gpu::TonemapConstants{
                                                      .sceneColorIndex = context.ShaderIndex(sceneColor),
                                                      .tonemapper = std::to_underlying(inputs.tonemapper),
                                                      .exposure = std::exp2(inputs.exposureEv),
                                                  });
                commands.Draw(3);
            });
    }
} // namespace render
