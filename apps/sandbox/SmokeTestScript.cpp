#include "SmokeTestScript.h"

#include <algorithm>
#include <array>
#include <fstream>
#include <string>

#include "core/Log.h"

namespace fs = std::filesystem;

using core::LogInfo;

namespace sandbox {
    namespace {
        // a 2x2 image of one grey level
        void WriteTga(const fs::path &path, char value) {
            std::array<char, 18 + 2 * 2 * 4> tga{};
            tga.fill(value);
            std::fill_n(tga.begin(), 18, '\0');
            tga[2] = 2;
            tga[12] = 2;
            tga[14] = 2;
            tga[16] = 32;
            tga[17] = 0x28;
            std::ofstream(path, std::ios::binary).write(tga.data(), std::ssize(tga));
        }
    } // namespace

    SmokeTestScript::SmokeTestScript(uint32_t frames) : m_frames(frames) {
        LogInfo("Smoke test: rendering {} frames", m_frames);
    }

    void SmokeTestScript::AddModels(SandboxModels &models, const std::optional<std::filesystem::path> &modelPath) {
        if (modelPath) {
            models.Add(*modelPath);
        }
    }

    scene::ObjectId SmokeTestScript::InitialSelection(const scene::Scene &scene) {
        return scene.LightObjects().front();
    }

    fs::path SmokeTestScript::WriteSkyFaces() {
        const fs::path folder = fs::temp_directory_path() / L"engine_smoke_sky";
        fs::create_directories(folder);
        for (const wchar_t *name : {L"px", L"nx", L"py", L"ny", L"pz", L"nz"}) {
            WriteTga(folder / (std::wstring(name) + L".tga"), static_cast<char>(120));
        }
        return folder;
    }

    void SmokeTestScript::AfterFrame(uint64_t framesRendered, core::Window &window,
                                     render::RendererSettings &settings) const {
        if (framesRendered == m_frames / 3 || framesRendered == 2 * m_frames / 3) {
            window.ToggleFullscreen();
        }
        if (framesRendered == m_frames / 2) {
            settings.drawPath = render::DrawPath::NonInstanced;
            LogInfo("Smoke test: draw path non-instanced from frame {}", framesRendered + 1);
        }
        if (framesRendered == m_frames) {
            window.Close();
        }
    }

    std::optional<fs::path> SmokeTestScript::ModelToDrop(uint64_t framesRendered) const {
        if (framesRendered != m_frames / 4) {
            return std::nullopt;
        }
        const fs::path folder = fs::temp_directory_path() / L"engine_smoke_model";
        fs::create_directories(folder);
        WriteTga(folder / L"smoke.tga", static_cast<char>(200));
        std::ofstream(folder / L"smoke.mtl") << "newmtl smoke\nmap_Kd smoke.tga\n";
        std::ofstream(folder / L"smoke.obj") << "mtllib smoke.mtl\n"
                                                "v 0 0 0\nv 1 0 0\nv 0 1 0\n"
                                                "vt 0 0\nvt 1 0\nvt 0 1\n"
                                                "usemtl smoke\nf 1/1 2/2 3/3\n";
        return folder / L"smoke.obj";
    }
} // namespace sandbox
