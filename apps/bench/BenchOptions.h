#ifndef D3D12_ENGINE_BENCHOPTIONS_H
#define D3D12_ENGINE_BENCHOPTIONS_H

// The bench's command-line options, and the name its results folder gets from them.

#include <cstdint>
#include <expected>
#include <filesystem>
#include <optional>
#include <span>
#include <string>
#include <string_view>

#include <DirectXMath.h>

#include "common/GridSetup.h"
#include "renderdata/RendererSettings.h"
#include "scene/CameraPath.h"

enum class BenchWindow : uint8_t { Borderless, Windowed };
enum class BenchLights : uint8_t { Stress, Sun, Off };

struct BenchSun {
    DirectX::XMFLOAT3 towardSun{}; // model file's coordinates
    float strength = 0.0f;
};

struct BenchOptions {
    std::optional<std::filesystem::path> modelPath;
    apps::GridMode gridMode = apps::GridMode::Dynamic;
    uint32_t count = 50'000;
    render::DrawPath drawPath = render::DrawPath::Instanced;
    uint32_t frames = 1000;
    uint32_t warmupFrames = 200;
    std::filesystem::path outDir = "results";
    BenchWindow window = BenchWindow::Borderless;
    std::optional<scene::CameraPose> camera; // model file's coordinates
    bool cameraAtPathStart = false;
    float fovDegrees = 60.0f;
    BenchLights lights = BenchLights::Stress;
    std::optional<BenchSun> sun;
};

inline constexpr std::string_view kBenchUsage =
    "Usage: bench.exe [--model FILE] [--grid static|dynamic] [--count N] [--instanced 1|0]\n"
    "                 [--frames N] [--warmup N] [--out DIR] [--window borderless|windowed]\n"
    "                 [--camera EX,EY,EZ,TX,TY,TZ|path-start] [--fov DEG] [--lights stress|sun|off]\n"
    "                 [--sun DX,DY,DZ,S]\n"
    "  --model FILE       the model to draw copies of; needs --count (default: a cube)\n"
    "  --grid MODE        static: uploaded once; dynamic: rebuilt and uploaded every frame (default)\n"
    "  --count N          copies in the grid, rounded up to a square n x n (default for the cube: 50000)\n"
    "  --instanced 1|0    1: one draw per bucket (default); 0: one draw per object\n"
    "  --frames N         measured frames, N >= 1 (default 1000)\n"
    "  --warmup N         frames rendered before measuring (default 200)\n"
    "  --out DIR          results folder (default results)\n"
    "  --window MODE      borderless: fullscreen at the monitor's resolution (default); windowed: 1280x720\n"
    "  --camera E,T       a fixed camera at eye E looking at T, in the model file's coordinates (default: the path)\n"
    "  --camera path-start  a fixed camera at the path's first pose\n"
    "  --fov DEG          vertical field of view, 0 < DEG < 180 (default 60)\n"
    "  --lights SET       stress: the sun and 4 point and spot lights (default); sun: the sun only;\n"
    "                     off: no lights, opaque models only, drawn unlit (no shadows)\n"
    "  --sun D,S          a white sun in direction D from the scene, in the model file's coordinates, strength S > 0";

[[nodiscard]] std::expected<BenchOptions, std::string> ParseBenchOptions(std::span<const std::string> args);

[[nodiscard]] std::filesystem::path BenchSceneName(const BenchOptions &options);

#endif // D3D12_ENGINE_BENCHOPTIONS_H
