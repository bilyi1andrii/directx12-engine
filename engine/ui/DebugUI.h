#ifndef D3D12_ENGINE_DEBUGUI_H
#define D3D12_ENGINE_DEBUGUI_H

// The debug UI: it owns ImGui and builds the editor's panels and the gizmo every frame. It only edits data the app
// hands it; the renderer draws the result.

#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

#include <DirectXMath.h>

#include "core/Window.h"
#include "renderdata/Lights.h"
#include "renderdata/RendererSettings.h"

struct ImDrawData;
struct ImGuiContext;

namespace ui {
    struct PassTime {
        std::string_view name;
        double ms = 0.0;
    };

    // what the panels and bars show, filled by app
    struct FrameStats {
        double fps = 0.0;
        double cpuRecordMs = 0.0;
        double gpuTotalMs = 0.0;
        std::span<const PassTime> gpuPasses;
        size_t objectCount = 0;
        std::string_view sceneInfo;
        DirectX::XMFLOAT3 cameraPosition{};
        float cameraSpeedScale = 1.0f;
    };

    struct Selection {
        std::string_view name;
        DirectX::XMFLOAT3 position{};
        bool movable = false;
        render::LocalLight *light = nullptr;
    };

    enum class SelectionAction : uint8_t { None, Moved, Delete };

    struct InspectorResult {
        SelectionAction action = SelectionAction::None;
        bool lightColorEditEnded = false;
    };

    class DebugUI {
    public:
        explicit DebugUI(const core::Window &window);
        ~DebugUI();

        DebugUI(const DebugUI &) = delete;
        DebugUI &operator=(const DebugUI &) = delete;
        DebugUI(DebugUI &&) = delete;
        DebugUI &operator=(DebugUI &&) = delete;

        // static, forwards to ImGui's current context
        [[nodiscard]] static bool HandleMessage(const core::WindowMessage &message);

        void NewFrame();

        [[nodiscard]] bool WantsMouse() const;
        [[nodiscard]] bool WantsKeyboard() const;

        // like WantsMouse, but hovering gizmo doesn't block camera
        [[nodiscard]] bool WantsMouseForCamera() const;

        // edits world in place, true if moved
        bool TransformGizmo(const DirectX::XMFLOAT4X4 &view, const DirectX::XMFLOAT4X4 &projection,
                            DirectX::XMFLOAT4X4 &world);

        // click on gizmo handle must not pick object behind it
        [[nodiscard]] bool GizmoWantsMouse() const;

        void ShowMenuBar(const FrameStats &stats, bool selectionMovable);
        void ShowStatusBar(const FrameStats &stats);

        void ShowRendererPanel(const FrameStats &stats, render::RendererSettings &settings);

        [[nodiscard]] InspectorResult ShowInspector(Selection *selection);

        void ShowEnvironmentPanel(render::LightEnvironment &environment);

        [[nodiscard]] ImDrawData *Render();

    private:
        enum class GizmoMode : uint8_t { Translate, Rotate, Scale };

        struct PanelRect {
            float x = 0.0f;
            float y = 0.0f;
            float height = 0.0f;
        };

        void ShowGizmoTools(bool enabled);
        [[nodiscard]] PanelRect LeftColumn() const;
        [[nodiscard]] PanelRect RightColumn() const;
        [[nodiscard]] float StatusBarHeight() const;

        ImGuiContext *m_context = nullptr;
        float m_dpiScale = 1.0f;
        GizmoMode m_gizmoMode = GizmoMode::Translate;
        bool m_gizmoDrawn = false;
        bool m_gizmoHovered = false;
        bool m_gizmoHoveredLastFrame = false; // camera updates before gizmo draws

        bool m_visible = true;
        bool m_showRenderer = true;
        bool m_showInspector = true;
        bool m_showEnvironment = true;
        bool m_showStatusBar = true;
        float m_menuBarHeight = 0.0f;
        float m_leftWidth = 0.0f;
        float m_rightWidth = 0.0f;
    };
} // namespace ui

#endif // D3D12_ENGINE_DEBUGUI_H
