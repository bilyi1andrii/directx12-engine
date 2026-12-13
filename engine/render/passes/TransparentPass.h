#ifndef D3D12_ENGINE_TRANSPARENTPASS_H
#define D3D12_ENGINE_TRANSPARENTPASS_H

// The pass that draws see-through surfaces over the solid ones, from the farthest to the nearest, so each one
// blends over what lies behind it. A two-sided surface is drawn twice: its far side first, then its near side.

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <utility>

#include "render/FrameGraph.h"
#include "render/GpuResources.h"
#include "renderdata/RendererSettings.h"
#include "renderdata/TransparentSort.h"
#include "rhi/PipelineCache.h"

namespace rhi {
    class CommandContext;
} // namespace rhi

namespace render {
    class TransparentPass {
    public:
        explicit TransparentPass(rhi::PipelineCache &pipelines);

        TransparentPass(const TransparentPass &) = delete;
        TransparentPass &operator=(const TransparentPass &) = delete;
        TransparentPass(TransparentPass &&) = delete;
        TransparentPass &operator=(TransparentPass &&) = delete;

        void AddTo(FrameGraph &graph, FgTexture color, FgTexture depth, FgTexture shadowMap,
                   const GpuResources &resources) const;

        void Record(rhi::CommandContext &context, const GpuResources &resources,
                    std::span<const TransparentObject> objects, LightingModel lighting) const;

    private:
        [[nodiscard]] static constexpr size_t PipelineIndex(VertexFormat format, LightingModel lighting,
                                                            bool farSide) noexcept {
            const size_t formatAndLighting =
                size_t{std::to_underlying(format)} * std::to_underlying(LightingModel::Count) +
                std::to_underlying(lighting);
            return formatAndLighting * 2 + (farSide ? 1 : 0);
        }
        [[nodiscard]] rhi::PipelineHandle Pipeline(VertexFormat format, LightingModel lighting, bool farSide) const {
            return m_pipelines[PipelineIndex(format, lighting, farSide)];
        }

        const rhi::PipelineCache &m_cache;
        static constexpr size_t kPipelineCount =
            size_t{std::to_underlying(VertexFormat::Count)} * std::to_underlying(LightingModel::Count) * 2;
        std::array<rhi::PipelineHandle, kPipelineCount> m_pipelines;
    };
} // namespace render

#endif // D3D12_ENGINE_TRANSPARENTPASS_H
