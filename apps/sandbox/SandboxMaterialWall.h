#ifndef D3D12_ENGINE_SANDBOXMATERIALWALL_H
#define D3D12_ENGINE_SANDBOXMATERIALWALL_H

// A wall of 4 × 4 gold spheres behind the sandbox's grid, to check how materials are shaded. Their surface turns from
// plastic to metal from the bottom row to the top, and from smooth to rough from left to right.

#include "assets/AssetCache.h"
#include "scene/Scene.h"

namespace sandbox {
    void AddMaterialWall(scene::Scene &scene, assets::AssetCache &assets, float z);
} // namespace sandbox

#endif // D3D12_ENGINE_SANDBOXMATERIALWALL_H
