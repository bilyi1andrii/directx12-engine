#ifndef D3D12_ENGINE_TONEMAPPASS_H
#define D3D12_ENGINE_TONEMAPPASS_H

// Turns the HDR scene colour into what the screen shows: one fullscreen triangle that reads the scene colour and
// writes the back buffer.

#include <cstdint>

#include "render/FrameGraph.h"
#include "rhi/PipelineCache.h"

namespace render {
    class TonemapPass {
    public:
        explicit TonemapPass(rhi::PipelineCache &pipelines);

        TonemapPass(const TonemapPass &) = delete;
        TonemapPass &operator=(const TonemapPass &) = delete;
        TonemapPass(TonemapPass &&) = delete;
        TonemapPass &operator=(TonemapPass &&) = delete;

        void AddTo(FrameGraph &graph, FgTexture sceneColor, FgTexture target, uint32_t targetView) const;

    private:
        const rhi::PipelineCache &m_pipelines;
        rhi::PipelineHandle m_pipeline;
    };
} // namespace render

#endif // D3D12_ENGINE_TONEMAPPASS_H
