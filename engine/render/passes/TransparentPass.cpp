#include "render/passes/TransparentPass.h"

#include <array>
#include <cstdint>
#include <limits>
#include <optional>
#include <string_view>

#include "render/FrameInputs.h"
#include "render/SceneColorFormat.h"
#include "render/passes/DrawConstantPacking.h"
#include "render/passes/ShadowPass.h"
#include "render/passes/VertexLayout.h"
#include "rhi/CommandContext.h"
#include "rhi/DepthFormat.h"

namespace render {
    TransparentPass::TransparentPass(rhi::PipelineCache &pipelines) : m_cache(pipelines), m_pipelines{} {
        constexpr std::array kSceneColorTargets{kSceneColorFormat};
        struct Variant {
            LightingModel lighting;
            bool farSide;
            std::wstring_view pixelShader;
            std::wstring_view name;
        };
        constexpr std::array kVariants{
            Variant{LightingModel::Pbr, false, L"ps_pbr_blend.cso", L"Transparent PBR PSO"},
            Variant{LightingModel::Pbr, true, L"ps_pbr_blend.cso", L"Transparent PBR far-side PSO"},
            Variant{LightingModel::BlinnPhong, false, L"ps_light_blend.cso", L"Transparent Blinn-Phong PSO"},
            Variant{LightingModel::BlinnPhong, true, L"ps_light_blend.cso", L"Transparent Blinn-Phong far-side PSO"},
        };
        for (const Variant &variant : kVariants) {
            m_pipelines[PipelineIndex(VertexFormat::Mesh, variant.lighting, variant.farSide)] = pipelines.Get({
                .vertexShader = L"vs_mesh.cso",
                .pixelShader = variant.pixelShader,
                .inputLayout = kVertexLayout,
                .blend = rhi::BlendMode::AlphaBlend,
                .cull = variant.farSide ? rhi::CullMode::Front : rhi::CullMode::Back, // far side draws back faces only
                .depth = rhi::DepthMode::TestOnly, // glass doesn't hide what's behind it
                .renderTargetFormats = kSceneColorTargets,
                .depthFormat = rhi::kDepthFormat,
                .name = variant.name,
            });
        }
    }

    void TransparentPass::AddTo(FrameGraph &graph, FgTexture color, FgTexture depth, FgTexture shadowMap,
                                const GpuResources &resources) const {
        graph.AddPass(
            "Transparent",
            [&](PassBuilder &builder) {
                builder.WriteColor(color, std::nullopt);
                builder.WriteDepth(depth, std::nullopt);
                builder.Read(shadowMap);
            },
            [this, &resources, shadowMap](PassContext &context) {
                BindShadowConstants(context, context.ShaderIndex(shadowMap));
                const FrameInputs &inputs = context.Inputs();
                Record(context.Commands(), resources, inputs.transparentObjects, inputs.lightingModel);
            });
    }

    void TransparentPass::Record(rhi::CommandContext &context, const GpuResources &resources,
                                 std::span<const TransparentObject> objects, LightingModel lighting) const {
        context.SetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        rhi::PipelineHandle currentPipeline;
        uint32_t currentGeometry = std::numeric_limits<uint32_t>::max();
        const auto drawWith = [&](rhi::PipelineHandle pipeline, const GpuMesh &mesh) {
            if (pipeline != currentPipeline) {
                context.SetPipelineState(m_cache.Native(pipeline));
                currentPipeline = pipeline;
            }
            context.DrawIndexed(mesh.indexCount, mesh.firstIndex, mesh.baseVertex);
        };

        for (const TransparentObject &object : objects) {
            const GpuMesh &mesh = resources.Mesh(object.key.mesh);
            const GpuGeometry &geometry = resources.Geometry(mesh.geometry);
            const MaterialInfo &material = resources.Material(object.key.material);
            if (mesh.geometry != currentGeometry) {
                context.SetVertexBuffer(geometry.vertices.VertexBufferView(geometry.vertexStride));
                context.SetIndexBuffer(geometry.indices.IndexBufferView(geometry.indexFormat));
                currentGeometry = mesh.geometry;
            }

            context.SetGraphicsRootConstants(gpu::kRootDrawConstants,
                                             gpu::DrawConstants{.instanceOffset = object.element,
                                                                .materialIndex = object.key.material.index,
                                                                .instanceBufferIndex = object.instanceBufferIndex});
            // far side first, so near side blends over it
            if (material.doubleSided) {
                drawWith(Pipeline(geometry.vertexFormat, lighting, true), mesh);
            }
            drawWith(Pipeline(geometry.vertexFormat, lighting, false), mesh);
        }
    }
} // namespace render
