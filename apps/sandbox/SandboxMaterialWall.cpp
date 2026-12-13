#include "SandboxMaterialWall.h"

#include <array>
#include <cstdint>
#include <format>

#include <DirectXMath.h>

#include "assets/Primitives.h"
#include "common/GridSetup.h"
#include "renderdata/Handles.h"
#include "renderdata/Material.h"

namespace sandbox {
    namespace {
        constexpr uint32_t kWallSide = 4;
        constexpr float kSphereSpacing = 2.5f;
        constexpr std::array<float, 4> kGold{1.0f, 0.766f, 0.336f, 1.0f}; // linear
    } // namespace

    void AddMaterialWall(scene::Scene &scene, assets::AssetCache &assets, float z) {
        const render::TextureHandle white = assets.SolidColor(255, 255, 255);
        constexpr float kStep = 1.0f / static_cast<float>(kWallSide - 1);
        const float firstX = -0.5f * static_cast<float>(kWallSide - 1) * kSphereSpacing;
        const float firstY = apps::kGridTop + assets::kSphereBounds.max.y;
        for (uint32_t row = 0; row < kWallSide; ++row) {
            for (uint32_t col = 0; col < kWallSide; ++col) {
                const float metallic = static_cast<float>(row) * kStep;
                const float roughness = static_cast<float>(col) * kStep;
                const render::MaterialHandle material = assets.Material(
                    {.albedo = white, .baseColor = kGold, .metallic = metallic, .roughness = roughness});
                DirectX::XMFLOAT4X4 world{};
                DirectX::XMStoreFloat4x4(
                    &world, DirectX::XMMatrixTranslation(firstX + static_cast<float>(col) * kSphereSpacing,
                                                         firstY + static_cast<float>(row) * kSphereSpacing, z));
                scene.AddObject(std::format("Sphere metallic {:.2f} roughness {:.2f}", metallic, roughness),
                                assets.SphereModel(material), world, scene::Mobility::Movable);
            }
        }
    }
} // namespace sandbox
