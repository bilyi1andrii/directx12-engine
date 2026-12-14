#ifndef D3D12_ENGINE_SANDBOXGRID_H
#define D3D12_ENGINE_SANDBOXGRID_H

// The sandbox's cube grid under the models. It is not part of the scene: its cubes cannot be selected or moved.
// A static grid is uploaded once, a dynamic one every frame and can show a new image.

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "SandboxOptions.h"
#include "assets/AssetCache.h"
#include "common/GridSetup.h"
#include "renderdata/Handles.h"
#include "renderdata/Model.h"
#include "renderdata/RenderList.h"
#include "sandbox/SceneSave.h"

namespace render {
    class GpuResources;
} // namespace render

namespace sandbox {
    inline constexpr std::wstring_view kDefaultGridTexture = L"data/textures/Endstone.jpg";

    class SandboxGrid {
    public:
        SandboxGrid(assets::AssetCache &assets, render::GpuResources &gpu, const SandboxOptions &options,
                    const std::optional<SandboxSave> &saved);

        SandboxGrid(const SandboxGrid &) = delete;
        SandboxGrid &operator=(const SandboxGrid &) = delete;
        SandboxGrid(SandboxGrid &&) = delete;
        SandboxGrid &operator=(SandboxGrid &&) = delete;

        void Submit(render::RenderList &list) const;

        [[nodiscard]] apps::GridMode Mode() const noexcept { return m_mode; }
        [[nodiscard]] uint32_t Count() const noexcept { return m_count; }
        [[nodiscard]] size_t CubeCount() const noexcept { return size_t{m_side} * m_side; }
        [[nodiscard]] std::string Describe() const;
        [[nodiscard]] float FarEdgeZ() const noexcept;
        [[nodiscard]] render::Aabb Bounds() const noexcept;

        [[nodiscard]] std::span<const render::StaticListHandle> StaticLists() const noexcept;

        void LoadDroppedTexture(const std::filesystem::path &path);

    private:
        assets::AssetCache &m_assets;
        render::GpuResources &m_gpu;
        uint32_t m_count;
        apps::GridMode m_mode;
        uint32_t m_side;
        std::vector<render::ModelPart> m_parts;
        std::optional<render::StaticListHandle> m_staticList;
    };
} // namespace sandbox

#endif // D3D12_ENGINE_SANDBOXGRID_H
