#include "SandboxScene.h"

#include <algorithm>
#include <array>
#include <set>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

#include <DirectXMath.h>

#include "SandboxLights.h"
#include "assets/ModelImporter.h"
#include "assets/TextureLoader.h"
#include "core/File.h"
#include "core/Log.h"
#include "core/Utf8.h"

namespace fs = std::filesystem;

namespace sandbox {
    namespace {
        constexpr std::wstring_view kSpinningCubeTexture = L"data/textures/diamante.jpg";

        scene::ObjectId AddCube(scene::Scene &scene, assets::AssetCache &assets, std::string name,
                                render::TextureHandle texture, float x, float z) {
            DirectX::XMFLOAT4X4 world{};
            DirectX::XMStoreFloat4x4(&world, DirectX::XMMatrixTranslation(x, 0.0f, z));
            return scene.AddObject(std::move(name), assets.CubeModel(texture), world, scene::Mobility::Movable);
        }
    } // namespace

    fs::path RepositoryRoot() {
        return (core::ExecutableDirectory() / L"../../..").lexically_normal();
    }

    std::vector<fs::path> FindAssetModels() {
        const fs::path root = RepositoryRoot() / L"assets";
        std::vector<fs::path> models;
        std::error_code ec;
        for (auto it = fs::recursive_directory_iterator(root, ec); !ec && it != fs::recursive_directory_iterator();
             it.increment(ec)) {
            if (assets::IsModelFile(it->path())) {
                models.push_back(it->path());
            }
        }
        std::ranges::sort(models);
        return models;
    }

    void AddDefaultModels(SandboxModels &models, const SandboxOptions &options,
                          const std::optional<SandboxSave> &saved) {
        if (options.modelPath) {
            models.Add(*options.modelPath);
            return;
        }
        std::set<fs::path> savedPaths;
        if (saved) {
            for (const SavedModel &model : saved->models) {
                savedPaths.insert(model.path);
            }
            savedPaths.insert(saved->removedModels.begin(), saved->removedModels.end());
            models.AddSaved(saved->models, saved->removedModels);
        }
        std::vector<fs::path> newModels = FindAssetModels();
        std::erase_if(newModels,
                      [&savedPaths](const fs::path &path) { return savedPaths.contains(path.lexically_normal()); });
        models.AddRow(newModels);
    }

    bool SetSky(scene::Scene &scene, assets::AssetCache &assets, const fs::path &folder) {
        constexpr std::array<std::wstring_view, 6> kFaceNames{L"px", L"nx", L"py", L"ny", L"pz", L"nz"};
        std::array<fs::path, 6> faces;
        std::error_code ec;
        for (auto it = fs::directory_iterator(folder, ec); !ec && it != fs::directory_iterator(); it.increment(ec)) {
            const auto face = std::ranges::find(kFaceNames, it->path().stem().native());
            if (face != kFaceNames.end()) {
                faces[static_cast<size_t>(face - kFaceNames.begin())] = it->path();
            }
        }
        if (std::ranges::any_of(faces, &fs::path::empty)) {
            core::LogWarning("Sky: {} needs the images px, nx, py, ny, pz and nz", core::ToUtf8(folder.native()));
            return false;
        }
        const std::optional<render::TextureHandle> sky = assets.LoadCubeTexture(faces);
        if (sky) {
            scene.Environment().sky = sky;
        }
        return sky.has_value();
    }

    SandboxCubes AddCubesAndLights(scene::Scene &scene, assets::AssetCache &assets, bool besideModels,
                                   const std::optional<SandboxSave> &saved) {
        SandboxCubes cubes;
        if (!besideModels) {
            cubes.spinning = AddCube(
                scene, assets, "Spinning cube",
                assets.LoadTexture(core::ExecutableDirectory() / kSpinningCubeTexture, assets::TextureUsage::Diffuse),
                0.0f, 0.0f);
        }
        const float z = besideModels ? kModelSize / 2 + 3.0f : 0.0f;
        cubes.named = {
            AddCube(scene, assets, "Orange cube", assets.SolidColor(230, 120, 30), -5.0f, z),
            AddCube(scene, assets, "Green cube", assets.SolidColor(60, 170, 70), 5.0f, z),
            AddCube(scene, assets, "Blue cube", assets.SolidColor(50, 110, 220), 0.0f, z + 5.0f),
        };
        if (saved && saved->environment) {
            scene.Environment() = *saved->environment;
        }
        AddLights(scene, assets, saved && saved->lights ? *saved->lights : DefaultLights(z));
        return cubes;
    }
} // namespace sandbox
