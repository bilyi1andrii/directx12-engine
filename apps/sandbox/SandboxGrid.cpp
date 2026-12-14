#include "SandboxGrid.h"

#include <format>

#include <DirectXMath.h>

#include "assets/Primitives.h"
#include "core/File.h"
#include "core/Log.h"
#include "core/Timer.h"
#include "core/Utf8.h"
#include "render/GpuResources.h"

namespace fs = std::filesystem;

using core::LogInfo;
using core::LogWarning;

namespace sandbox {
    namespace {
        uint32_t ResolveCount(const SandboxOptions &options, const std::optional<SandboxSave> &saved) {
            if (options.gridCount) {
                return *options.gridCount;
            }
            return saved && saved->gridCount > 0 ? saved->gridCount : apps::kDefaultGridCount;
        }

        apps::GridMode ResolveMode(const SandboxOptions &options, const std::optional<SandboxSave> &saved) {
            if (options.gridMode) {
                return *options.gridMode;
            }
            return saved ? apps::ParseGridMode(saved->gridMode).value_or(apps::GridMode::Dynamic)
                         : apps::GridMode::Dynamic;
        }

        void SubmitCubes(render::RenderList &list, std::span<const render::ModelPart> parts, uint32_t side) {
            DirectX::XMFLOAT4X4 base{};
            DirectX::XMStoreFloat4x4(&base, DirectX::XMMatrixTranslation(0.0f, apps::kGridHeight, 0.0f));
            render::SubmitGrid(list, parts, base, side, side, apps::kGridSpacing, apps::kGridSpacing);
        }
    } // namespace

    SandboxGrid::SandboxGrid(assets::AssetCache &assets, render::GpuResources &gpu, const SandboxOptions &options,
                             const std::optional<SandboxSave> &saved)
        : m_assets(assets), m_gpu(gpu), m_count(ResolveCount(options, saved)), m_mode(ResolveMode(options, saved)),
          m_side(apps::GridSide(m_count)) {
        const fs::path texturePath = options.texturePath.value_or(core::ExecutableDirectory() / kDefaultGridTexture);
        m_parts = m_assets.CubeModel(m_assets.LoadTexture(texturePath, assets::TextureUsage::Diffuse)).parts;
        if (m_mode == apps::GridMode::Static) {
            render::RenderList cubes;
            SubmitCubes(cubes, m_parts, m_side);
            m_staticList = m_gpu.CreateStaticList(cubes, L"Grid/Instances");
        }
        LogInfo("Grid: {} x {} = {} cubes, {}", m_side, m_side, CubeCount(), apps::ToString(m_mode));
    }

    void SandboxGrid::Submit(render::RenderList &list) const {
        if (m_mode == apps::GridMode::Dynamic) {
            SubmitCubes(list, m_parts, m_side);
        }
    }

    std::string SandboxGrid::Describe() const {
        return std::format("grid {} x {}, {}", m_side, m_side, apps::ToString(m_mode));
    }

    float SandboxGrid::FarEdgeZ() const noexcept {
        return 0.5f * static_cast<float>(m_side - 1) * apps::kGridSpacing + assets::kCubeBounds.max.z;
    }

    render::Aabb SandboxGrid::Bounds() const noexcept {
        const float half = FarEdgeZ();
        return {.min = {-half, apps::kGridHeight + assets::kCubeBounds.min.y, -half},
                .max = {half, apps::kGridHeight + assets::kCubeBounds.max.y, half}};
    }

    std::span<const render::StaticListHandle> SandboxGrid::StaticLists() const noexcept {
        if (!m_staticList) {
            return {};
        }
        return {&*m_staticList, 1};
    }

    void SandboxGrid::LoadDroppedTexture(const fs::path &path) {
        core::Timer timer;
        const std::string name = core::ToUtf8(path.filename().wstring());
        if (m_mode != apps::GridMode::Dynamic) {
            LogWarning("Dropped {}: a static grid keeps its texture (start with --grid dynamic)", name);
            return;
        }

        const render::TextureHandle texture = m_assets.LoadTexture(path, assets::TextureUsage::Diffuse);
        if (texture == m_gpu.UnloadedTexture()) {
            LogWarning("Dropped {}: neither a model (.gltf, .glb, .obj, .fbx) nor a readable image", name);
            return;
        }
        m_parts = m_assets.CubeModel(texture).parts;
        LogInfo("Dropped {}: grid texture, loaded in {:.0f} ms", name, timer.ElapsedMs());
    }
} // namespace sandbox
