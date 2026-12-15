#ifndef D3D12_ENGINE_SANDBOXLIGHTS_H
#define D3D12_ENGINE_SANDBOXLIGHTS_H

// The sandbox's lights, each shown as a small sphere in its colour.

#include <span>
#include <vector>

#include "assets/AssetCache.h"
#include "sandbox/SceneSave.h"
#include "scene/Scene.h"

namespace sandbox {
    [[nodiscard]] std::vector<SavedLight> DefaultLights(float z);

    void AddLights(scene::Scene &scene, assets::AssetCache &cache, std::span<const SavedLight> lights);

    [[nodiscard]] std::vector<SavedLight> SceneLights(const scene::Scene &scene);

    void RecolorMarker(scene::Scene &scene, assets::AssetCache &cache, scene::ObjectId id);
} // namespace sandbox

#endif // D3D12_ENGINE_SANDBOXLIGHTS_H
