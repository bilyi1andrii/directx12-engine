#include "BenchOptions.h"

#include <algorithm>
#include <array>
#include <format>
#include <optional>
#include <ranges>
#include <vector>

#include "common/OptionValues.h"
#include "core/Utf8.h"

namespace fs = std::filesystem;

using apps::ParseFloat;
using apps::ParseUint32;

namespace {
    constexpr std::array<std::string_view, 12> kOptionNames{"--model",  "--grid",   "--count",  "--instanced",
                                                            "--frames", "--warmup", "--out",    "--window",
                                                            "--camera", "--fov",    "--lights", "--sun"};

    std::vector<float> ParseFloats(std::string_view text) {
        std::vector<float> values;
        for (const auto part : std::views::split(text, ',')) {
            const std::optional<float> value = ParseFloat(std::string_view(part.begin(), part.end()));
            if (!value) {
                return {};
            }
            values.push_back(*value);
        }
        return values;
    }

    std::optional<scene::CameraPose> ParsePose(std::string_view text) {
        const std::vector<float> v = ParseFloats(text);
        if (v.size() != 6) {
            return std::nullopt;
        }
        return scene::CameraPose{.position = {v[0], v[1], v[2]}, .target = {v[3], v[4], v[5]}};
    }

    std::optional<BenchSun> ParseSun(std::string_view text) {
        const std::vector<float> v = ParseFloats(text);
        if (v.size() != 4 || v[3] <= 0.0f || (v[0] == 0.0f && v[1] == 0.0f && v[2] == 0.0f)) {
            return std::nullopt;
        }
        return BenchSun{.towardSun = {v[0], v[1], v[2]}, .strength = v[3]};
    }
} // namespace

std::expected<BenchOptions, std::string> ParseBenchOptions(std::span<const std::string> args) {
    BenchOptions options;
    std::vector<std::string_view> seen;
    for (size_t i = 0; i < args.size(); ++i) {
        const std::string_view arg = args[i];
        if (std::ranges::find(kOptionNames, arg) == kOptionNames.end()) {
            return std::unexpected(std::format("Unknown argument '{}'", arg));
        }
        if (std::ranges::find(seen, arg) != seen.end()) {
            return std::unexpected(std::format("{} is given more than once", arg));
        }
        seen.push_back(arg);
        if (i + 1 == args.size()) {
            return std::unexpected(std::format("{} needs a value", arg));
        }
        const std::string_view value = args[++i];

        if (arg == "--model") {
            if (value.empty()) {
                return std::unexpected("--model needs a file");
            }
            options.modelPath = core::PathFromUtf8(value);
        } else if (arg == "--grid") {
            const std::optional<apps::GridMode> mode = apps::ParseGridMode(value);
            if (!mode) {
                return std::unexpected(std::format("--grid needs static or dynamic, got '{}'", value));
            }
            options.gridMode = *mode;
        } else if (arg == "--count") {
            const std::optional<uint32_t> count = ParseUint32(value);
            if (!count) {
                return std::unexpected(std::format("--count needs a number of copies >= 0, got '{}'", value));
            }
            options.count = *count;
        } else if (arg == "--instanced") {
            if (value != "0" && value != "1") {
                return std::unexpected(std::format("--instanced needs 1 or 0, got '{}'", value));
            }
            options.drawPath = value == "1" ? render::DrawPath::Instanced : render::DrawPath::NonInstanced;
        } else if (arg == "--frames") {
            const std::optional<uint32_t> frames = ParseUint32(value);
            if (!frames || *frames == 0) {
                return std::unexpected(std::format("--frames needs a frame count >= 1, got '{}'", value));
            }
            options.frames = *frames;
        } else if (arg == "--warmup") {
            const std::optional<uint32_t> frames = ParseUint32(value);
            if (!frames) {
                return std::unexpected(std::format("--warmup needs a frame count >= 0, got '{}'", value));
            }
            options.warmupFrames = *frames;
        } else if (arg == "--window") {
            if (value != "borderless" && value != "windowed") {
                return std::unexpected(std::format("--window needs borderless or windowed, got '{}'", value));
            }
            options.window = value == "borderless" ? BenchWindow::Borderless : BenchWindow::Windowed;
        } else if (arg == "--camera") {
            if (value == "path-start") {
                options.cameraAtPathStart = true;
                continue;
            }
            options.camera = ParsePose(value);
            if (!options.camera) {
                return std::unexpected(std::format("--camera needs six numbers EX,EY,EZ,TX,TY,TZ, got '{}'", value));
            }
        } else if (arg == "--fov") {
            const std::optional<float> fov = ParseFloat(value);
            if (!fov || *fov <= 0.0f || *fov >= 180.0f) {
                return std::unexpected(std::format("--fov needs degrees between 0 and 180, got '{}'", value));
            }
            options.fovDegrees = *fov;
        } else if (arg == "--lights") {
            if (value == "stress") {
                options.lights = BenchLights::Stress;
            } else if (value == "sun") {
                options.lights = BenchLights::Sun;
            } else if (value == "off") {
                options.lights = BenchLights::Off;
            } else {
                return std::unexpected(std::format("--lights needs stress, sun or off, got '{}'", value));
            }
        } else if (arg == "--sun") {
            options.sun = ParseSun(value);
            if (!options.sun) {
                return std::unexpected(
                    std::format("--sun needs a direction DX,DY,DZ (not zero) and a strength > 0, got '{}'", value));
            }
        } else {
            if (value.empty()) {
                return std::unexpected("--out needs a folder");
            }
            options.outDir = core::PathFromUtf8(value);
        }
    }
    if (options.modelPath && std::ranges::find(seen, std::string_view{"--count"}) == seen.end()) {
        return std::unexpected("--model needs --count, the number of copies");
    }
    if (options.sun && options.lights == BenchLights::Off) {
        return std::unexpected("--sun needs --lights stress or sun");
    }
    return options;
}

fs::path BenchSceneName(const BenchOptions &options) {
    if (!options.modelPath) {
        return L"cube";
    }
    const fs::path full = fs::absolute(*options.modelPath).lexically_normal();
    const std::wstring folder = full.parent_path().filename().wstring();
    return folder.empty() ? full.stem().wstring() : folder + L"-" + full.stem().wstring();
}
