#ifndef D3D12_ENGINE_SCENESAVE_H
#define D3D12_ENGINE_SCENESAVE_H

// Reads and writes saves/sandbox.json: where the models and cubes the user moved stand, which ones were deleted, the
// lights and the sky.

#include <cstdint>
#include <expected>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include <DirectXMath.h>

#include "core/Error.h"
#include "renderdata/Lights.h"

namespace sandbox {
    inline constexpr int kSaveVersion = 1;

    struct SavedCube {
        std::string name;
        DirectX::XMFLOAT4X4 world{};
    };

    struct SavedModel {
        std::filesystem::path path;
        DirectX::XMFLOAT4X4 world{};
    };

    struct SavedLight {
        std::string name;
        DirectX::XMFLOAT4X4 world{};
        render::LocalLight light;
    };

    struct SandboxSave {
        uint32_t gridCount = 0;
        std::string gridMode;
        std::optional<render::LightEnvironment> environment;
        std::optional<std::filesystem::path> sky; // folder of the six cubemap faces
        std::optional<std::vector<SavedLight>> lights;
        std::vector<SavedCube> cubes;
        std::vector<std::string> removedCubes;
        std::vector<SavedModel> models;
        std::vector<std::filesystem::path> removedModels;
    };

    [[nodiscard]] std::expected<SandboxSave, core::Error> ReadSandboxSave(const std::filesystem::path &file,
                                                                          const std::filesystem::path &root);

    [[nodiscard]] std::expected<void, std::string>
    WriteSandboxSave(const std::filesystem::path &file, const SandboxSave &save, const std::filesystem::path &root);
} // namespace sandbox

#endif // D3D12_ENGINE_SCENESAVE_H
