#include "SandboxLights.h"

#include <cmath>

#include <DirectXMath.h>

#include "renderdata/Handles.h"
#include "renderdata/Lights.h"
#include "renderdata/Material.h"

namespace sandbox {
    namespace {
        using DirectX::XMFLOAT3;
        using DirectX::XMFLOAT4X4;
        using render::LightType;

        constexpr XMFLOAT3 kSpotDirection{-0.3f, -1.0f, 1.2f};

        constexpr float kMarkerRadius = 0.25f;

        [[nodiscard]] XMFLOAT4X4 MarkerWorld(const XMFLOAT3 &position, const XMFLOAT3 &direction) {
            using namespace DirectX;

            const XMVECTOR forward = XMVector3Normalize(XMLoadFloat3(&direction));
            const XMVECTOR up = std::abs(XMVectorGetY(forward)) > 0.99f ? XMVectorSet(0.0f, 0.0f, 1.0f, 0.0f)
                                                                        : XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f);
            XMFLOAT4X4 world{};
            XMStoreFloat4x4(&world,
                            XMMatrixScaling(kMarkerRadius, kMarkerRadius, kMarkerRadius) *
                                XMMatrixInverse(nullptr, XMMatrixLookToLH(XMLoadFloat3(&position), forward, up)));
            return world;
        }

        [[nodiscard]] render::MaterialHandle MarkerMaterial(assets::AssetCache &cache, const XMFLOAT3 &color) {
            return cache.Material({.albedo = cache.SolidColor(255, 255, 255),
                                   .shading = render::Shading::Unlit,
                                   .baseColor = {color.x, color.y, color.z, 1.0f}});
        }
    } // namespace

    std::vector<SavedLight> DefaultLights(float z) {
        const auto point = [z](const char *name, const XMFLOAT3 &color, const XMFLOAT3 &position) {
            return SavedLight{.name = name,
                              .world = MarkerWorld({position.x, position.y, position.z + z}, {0.0f, 0.0f, 1.0f}),
                              .light = {.type = LightType::Point, .color = color, .strength = 3.5f}};
        };
        const auto spot = [z](const char *name, const XMFLOAT3 &color, const XMFLOAT3 &position) {
            return SavedLight{.name = name,
                              .world = MarkerWorld({position.x, position.y, position.z + z}, kSpotDirection),
                              .light = {.type = LightType::Spot, .color = color, .strength = 1.5f}};
        };
        return {point("Point light 1", {0.0f, 0.0f, 1.0f}, {-6.0f, 0.0f, 6.0f}),
                point("Point light 2", {1.0f, 0.0f, 0.0f}, {6.0f, 0.0f, 6.0f}),
                spot("Spot light 1", {1.0f, 0.55f, 0.2f}, {5.0f, 2.0f, 12.0f}),
                spot("Spot light 2", {0.0f, 1.0f, 0.0f}, {-5.0f, 2.0f, 12.0f})};
    }

    void AddLights(scene::Scene &scene, assets::AssetCache &cache, std::span<const SavedLight> lights) {
        for (const SavedLight &saved : lights) {
            scene.AddLight(saved.name, cache.SphereModel(MarkerMaterial(cache, saved.light.color)), saved.world,
                           saved.light);
        }
    }

    std::vector<SavedLight> SceneLights(const scene::Scene &scene) {
        std::vector<SavedLight> lights;
        for (const scene::ObjectId id : scene.LightObjects()) {
            const scene::SceneObject &object = scene.Object(id);
            lights.push_back({.name = object.name, .world = object.world, .light = *scene.Light(id)});
        }
        return lights;
    }

    void RecolorMarker(scene::Scene &scene, assets::AssetCache &cache, scene::ObjectId id) {
        scene.SetObjectMaterial(id, MarkerMaterial(cache, scene.Light(id)->color));
    }
} // namespace sandbox
