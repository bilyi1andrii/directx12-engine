#include "BenchReport.h"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <format>
#include <string>
#include <string_view>
#include <vector>

#include "bench/BenchOutput.h"
#include "common/AppChecks.h"
#include "common/GridSetup.h"
#include "core/Log.h"
#include "core/Utf8.h"
#include "renderdata/RendererSettings.h"
#include "scene/CameraPath.h"

namespace fs = std::filesystem;
namespace chrono = std::chrono;

using core::LogError;
using core::LogInfo;

namespace bench {
    namespace {
#if defined(__SANITIZE_ADDRESS__)
        constexpr std::string_view kBuildConfig = ENGINE_BUILD_CONFIG " (ASan)";
#else
        constexpr std::string_view kBuildConfig = ENGINE_BUILD_CONFIG;
#endif

        std::string DescribePose(const scene::CameraPose &pose) {
            return std::format("eye {} {} {}, target {} {} {}", pose.position.x, pose.position.y, pose.position.z,
                               pose.target.x, pose.target.y, pose.target.z);
        }

        std::string DescribeSun(const BenchSun &sun) {
            return std::format("toward {} {} {}, strength {}", sun.towardSun.x, sun.towardSun.y, sun.towardSun.z,
                               sun.strength);
        }

        std::string DescribeSunField(const BenchOptions &options) {
            if (options.sun) {
                return DescribeSun(*options.sun);
            }
            return options.lights == BenchLights::None ? "none" : "default";
        }

        std::string DescribeCamera(const BenchOptions &options) {
            if (options.cameraAtPathStart) {
                return "path start";
            }
            return options.camera ? DescribePose(*options.camera) : "path";
        }

        std::vector<RunField> RunInfo(const BenchOptions &options, const BenchRun &run, std::string_view started,
                                      double medianFrameMs, double medianRecordMs, double medianGpuMs) {
            const bool instanced = options.drawPath == render::DrawPath::Instanced;
            std::vector<RunField> fields{
                {"engine", std::string(kEngineName)},
                {"scene", core::ToUtf8(BenchSceneName(options).native())},
                {"grid", std::string(apps::ToString(options.gridMode))},
                {"objects", std::format("{} (--count {})", run.objectCount, options.count)},
                {"model", options.modelPath ? core::ToUtf8(options.modelPath->native()) : "cube"},
                {"parts", std::format("{}", run.partCount)},
                {"instances", std::format("{}", run.objectCount * run.partCount)},
                {"transparent_parts", std::format("{}", run.transparentPartCount)},
                {"transparent_draws", std::format("{}", run.objectCount * run.transparentDrawsPerObject)},
                {"triangles", std::format("{}", run.triangleCount)},
                {"textures", std::format("{}", run.textureCount)},
                {"texture_bytes", std::format("{}", run.textureBytes)},
                {"lights", run.lights},
                {"sun", DescribeSunField(options)},
                {"draw_path", instanced ? "instanced" : "non-instanced"},
                {"resolution", std::format("{}x{}", run.width, run.height)},
                {"window", options.window == BenchWindow::Borderless ? "borderless fullscreen" : "windowed"},
                {"camera", DescribeCamera(options)},
                {"fov", std::format("{}", options.fovDegrees)},
                {"vsync", "off"},
                {"tearing", run.tearingSupported ? "supported" : "not supported"},
                {"warmup_frames", std::format("{}", options.warmupFrames)},
                {"measured_frames", std::format("{}", options.frames)},
                {"build", std::string(kBuildConfig)},
                {"gpu", run.adapterName},
                {"driver", run.driverVersion},
                {"started", std::string(started)},
                {"median_cpu_frame_ms", std::format("{:.4f}", medianFrameMs)},
                {"median_cpu_record_ms", std::format("{:.4f}", medianRecordMs)},
                {"median_gpu_total_ms", std::format("{:.4f}", medianGpuMs)},
            };
            for (size_t pass = 0; pass < run.gpuPasses.size(); ++pass) {
                const double median = Median(run.timings, [pass](const FrameTiming &t) { return t.gpuPassMs[pass]; });
                fields.push_back({"median_" + GpuPassColumn(run.gpuPasses[pass]), std::format("{:.4f}", median)});
            }
            return fields;
        }
    } // namespace

    int ReportRun(const BenchOptions &options, const std::expected<BenchRun, std::string> &outcome,
                  chrono::system_clock::time_point started, [[maybe_unused]] const rhi::ValidationStats &validation) {
        if (!outcome) {
            LogError("{}; nothing written", outcome.error());
            return kExitBenchFailed;
        }
        const BenchRun &run = *outcome;

        const uint64_t expectedFrames = uint64_t{options.warmupFrames} + options.frames;
        if (run.result.framesRendered != expectedFrames) {
            LogError("Bench stopped early: {} of {} frames rendered; nothing written", run.result.framesRendered,
                     expectedFrames);
            return kExitBenchFailed;
        }

        const double medianFrameMs = Median(run.timings, [](const FrameTiming &t) { return t.cpuFrameMs; });
        const double medianRecordMs = Median(run.timings, [](const FrameTiming &t) { return t.cpuRecordMs; });
        const double medianGpuMs = Median(run.timings, [](const FrameTiming &t) { return t.gpuTotalMs; });
        LogInfo("Measured {} frames: medians cpu_frame_ms {:.3f}, cpu_record_ms {:.3f}, gpu_total_ms {:.3f}",
                run.timings.size(), medianFrameMs, medianRecordMs, medianGpuMs);

        const std::string timestamp = FolderTimestamp(started);
        const std::vector<RunField> fields =
            RunInfo(options, run, timestamp, medianFrameMs, medianRecordMs, medianGpuMs);
        const std::expected<fs::path, std::string> folder =
            WriteResults(options.outDir, BenchSceneName(options), timestamp, run.gpuPasses, run.timings, fields);
        if (!folder) {
            LogError("Results not written: {}", folder.error());
            return kExitBenchFailed;
        }
        LogInfo("Results: {}", core::ToUtf8(folder->native()));

#if defined(_DEBUG)
        return apps::SmokeTestExitCode(expectedFrames, run.result, validation);
#else
        return run.result.exitCode;
#endif
    }
} // namespace bench
