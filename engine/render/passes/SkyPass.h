#ifndef D3D12_ENGINE_SKYPASS_H
#define D3D12_ENGINE_SKYPASS_H

// Draws the sky cubemap behind the scene.
// It is one triangle on the far plane, depth tested but not written.

#include "render/FrameGraph.h"
#include "rhi/PipelineCache.h"

namespace render {
    class SkyPass {
    public:
        explicit SkyPass(rhi::PipelineCache &pipelines);

        SkyPass(const SkyPass &) = delete;
        SkyPass &operator=(const SkyPass &) = delete;
        SkyPass(SkyPass &&) = delete;
        SkyPass &operator=(SkyPass &&) = delete;

        void AddTo(FrameGraph &graph, FgTexture sceneColor, FgTexture sceneDepth) const;

    private:
        const rhi::PipelineCache &m_pipelines;
        rhi::PipelineHandle m_pipeline;
    };
} // namespace render

#endif // D3D12_ENGINE_SKYPASS_H
