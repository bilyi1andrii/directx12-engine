#include "ui/DebugUI.h"

#include <algorithm>
#include <array>
#include <cfloat>
#include <format>
#include <stdexcept>
#include <utility>

#include <imgui.h>
#include <imgui_impl_win32.h>
// After imgui.h: ImGuizmo.h uses its types
#include <ImGuizmo.h>

#include "ui/EditorTheme.h"
#include "ui/LightControls.h"
#include "ui/Properties.h"

// imgui_impl_win32.h declares it only inside "#if 0", so that the header needs no <windows.h>
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace ui {
    namespace {
        constexpr float kPanelWidth = 320.0f;
        constexpr float kMinPanelWidth = 220.0f;
        constexpr float kMaxPanelWidthShare = 0.45f;
        constexpr float kInspectorHeightShare = 0.5f;
        constexpr float kSelectionNameScale = 1.15f;
        constexpr float kMinPopupButtonWidth = 5.0f;

        constexpr ImGuiWindowFlags kPanelFlags = ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
                                                 ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoSavedSettings;

        bool BeginPanel(const char *name, ImVec2 position, float pivotX, float height, float minWidth, float &width) {
            const float maxWidth = std::max(minWidth, ImGui::GetIO().DisplaySize.x * kMaxPanelWidthShare);
            width = std::clamp(width, minWidth, maxWidth);
            height = std::max(height, 0.0f);
            ImGui::SetNextWindowPos(position, ImGuiCond_Always, ImVec2(pivotX, 0.0f));
            ImGui::SetNextWindowSize(ImVec2(width, height), ImGuiCond_Always);
            ImGui::SetNextWindowSizeConstraints(ImVec2(minWidth, height), ImVec2(maxWidth, height));
            const bool open = ImGui::Begin(name, nullptr, kPanelFlags);
            width = ImGui::GetWindowWidth();
            return open;
        }

        void StatusDivider() {
            ImGui::SameLine();
            ImGui::TextDisabled("|");
            ImGui::SameLine();
        }

        bool Keys() {
            // W, E, R switch mode, Backspace deletes, unless typing or flying
            return !ImGui::GetIO().WantCaptureKeyboard && !ImGui::IsMouseDown(ImGuiMouseButton_Right);
        }

        void ShowControlsHelp() {
            struct Control {
                const char *action;
                const char *keys;
            };
            constexpr std::array kControls{
                Control{"Look around", "Right mouse button + mouse"},
                Control{"Fly", "W A S D, Space / Left Shift"},
                Control{"Camera speed", "Right mouse button + wheel"},
                Control{"Select", "Left click; click on nothing to deselect"},
                Control{"Move, rotate, scale", "W, E, R, then drag the gizmo's handles"},
                Control{"Delete the selection", "Backspace"},
                Control{"Draw path", "I"},
                Control{"VSync", "V"},
                Control{"Fullscreen", "F11 or Alt+Enter"},
                Control{"Hide the UI", "Tab"},
                Control{"Quit", "Esc"},
                Control{"Load a file", "Drop a model, an image or a sky folder on the window"},
            };
            if (ImGui::BeginTable("##controls", 2, ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_RowBg)) {
                for (const Control &control : kControls) {
                    ImGui::TableNextRow();
                    ImGui::TableNextColumn();
                    ImGui::TextUnformatted(control.action);
                    ImGui::TableNextColumn();
                    ImGui::TextDisabled("%s", control.keys);
                }
                ImGui::EndTable();
            }
        }
    } // namespace

    DebugUI::DebugUI(const core::Window &window) {
        IMGUI_CHECKVERSION();
        m_context = ImGui::CreateContext();

        ImGuiIO &io = ImGui::GetIO();
        io.IniFilename = nullptr; // no imgui.ini next to exe
        // Keyboard navigation stays off: a focused panel would keep WantCaptureKeyboard and block the camera keys

        m_dpiScale = ImGui_ImplWin32_GetDpiScaleForHwnd(window.Handle());
        ApplyEditorStyle(m_dpiScale);
        LoadEditorFont();
        m_leftWidth = kPanelWidth * m_dpiScale;
        m_rightWidth = kPanelWidth * m_dpiScale;

        if (!ImGui_ImplWin32_Init(window.Handle())) {
            ImGui::DestroyContext(m_context);
            throw std::runtime_error("ImGui: the Win32 backend failed to initialize");
        }
    }

    DebugUI::~DebugUI() {
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext(m_context);
    }

    bool DebugUI::HandleMessage(const core::WindowMessage &message) {
        return ImGui_ImplWin32_WndProcHandler(message.hwnd, message.message, message.wParam, message.lParam) != 0;
    }

    void DebugUI::NewFrame() {
        ImGui_ImplWin32_NewFrame();
        // window may move to another monitor
        const float dpiScale = ImGui_ImplWin32_GetDpiScaleForHwnd(ImGui::GetMainViewport()->PlatformHandleRaw);
        if (dpiScale != m_dpiScale) {
            m_leftWidth *= dpiScale / m_dpiScale;
            m_rightWidth *= dpiScale / m_dpiScale;
            m_dpiScale = dpiScale;
            ApplyEditorStyle(dpiScale);
        }
        ImGui::NewFrame();
        ImGuizmo::BeginFrame();
        m_gizmoDrawn = false;
        m_gizmoHoveredLastFrame = m_gizmoHovered;
        m_gizmoHovered = false;
        m_menuBarHeight = 0.0f;
        if (!ImGui::GetIO().WantCaptureKeyboard && ImGui::IsKeyPressed(ImGuiKey_Tab, false)) {
            m_visible = !m_visible;
        }
    }

    bool DebugUI::WantsMouse() const {
        return ImGui::GetIO().WantCaptureMouse;
    }

    bool DebugUI::WantsMouseForCamera() const {
        return ImGui::GetIO().WantCaptureMouse && !m_gizmoHoveredLastFrame;
    }

    bool DebugUI::WantsKeyboard() const {
        return ImGui::GetIO().WantCaptureKeyboard;
    }

    bool DebugUI::TransformGizmo(const DirectX::XMFLOAT4X4 &view, const DirectX::XMFLOAT4X4 &projection,
                                 DirectX::XMFLOAT4X4 &world) {
        using namespace DirectX;

        if (!m_visible) {
            return false;
        }
        const XMVECTOR clip = XMVector4Transform(XMVectorSet(world._41, world._42, world._43, 1.0f),
                                                 XMLoadFloat4x4(&view) * XMLoadFloat4x4(&projection));
        constexpr float kMinDistance = 0.001f;
        constexpr float kImGuizmoMinClipZ = 0.001f; // ImGuizmo's own clip limit
        // skip if behind camera, unless dragging
        if ((XMVectorGetW(clip) < kMinDistance || XMVectorGetZ(clip) < kImGuizmoMinClipZ) && !ImGuizmo::IsUsing()) {
            return false;
        }
        const ImGuiIO &io = ImGui::GetIO();
        ImGuizmo::SetRect(0.0f, 0.0f, io.DisplaySize.x, io.DisplaySize.y);
        ImGuizmo::AllowAxisFlip(false);
        const ImGuizmo::OPERATION operation = m_gizmoMode == GizmoMode::Rotate  ? ImGuizmo::ROTATE
                                              : m_gizmoMode == GizmoMode::Scale ? ImGuizmo::SCALE
                                                                                : ImGuizmo::TRANSLATE;
        // scale along object's own axes
        const ImGuizmo::MODE space = m_gizmoMode == GizmoMode::Scale ? ImGuizmo::LOCAL : ImGuizmo::WORLD;
        const bool moved = ImGuizmo::Manipulate(&view.m[0][0], &projection.m[0][0], operation, space, &world.m[0][0]);
        m_gizmoDrawn = true;
        m_gizmoHovered = !ImGuizmo::IsUsing() && ImGuizmo::IsOver();
        return moved;
    }

    bool DebugUI::GizmoWantsMouse() const {
        return m_gizmoDrawn && (ImGuizmo::IsOver() || ImGuizmo::IsUsing());
    }

    void DebugUI::ShowMenuBar(const FrameStats &stats, bool selectionMovable) {
        if (!m_visible || !ImGui::BeginMainMenuBar()) {
            return;
        }
        m_menuBarHeight = ImGui::GetWindowHeight();
        if (ImGui::BeginMenu("View")) {
            ImGui::MenuItem("Renderer", nullptr, &m_showRenderer);
            ImGui::MenuItem("Inspector", nullptr, &m_showInspector);
            ImGui::MenuItem("Environment", nullptr, &m_showEnvironment);
            ImGui::MenuItem("Status bar", nullptr, &m_showStatusBar);
            ImGui::Separator();
            if (ImGui::MenuItem("Hide UI", "Tab")) {
                m_visible = false;
            }
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Help")) {
            ShowControlsHelp();
            ImGui::EndMenu();
        }

        ShowGizmoTools(selectionMovable);

        char fps[64] = "Measuring...";
        if (stats.fps > 0.0) {
            *std::format_to_n(fps, sizeof(fps) - 1, "{:.1f} FPS  {:.2f} ms", stats.fps, 1000.0 / stats.fps).out = '\0';
        }
        const float fpsWidth = ImGui::CalcTextSize(fps).x + ImGui::GetStyle().ItemSpacing.x * 2.0f;
        ImGui::SetCursorPosX(std::max(ImGui::GetCursorPosX(), ImGui::GetWindowWidth() - fpsWidth));
        ImGui::TextUnformatted(fps);
        ImGui::EndMainMenuBar();
    }

    void DebugUI::ShowGizmoTools(bool enabled) {
        struct Tool {
            const char *label;
            const char *tooltip;
            ImGuiKey key;
            GizmoMode mode;
        };
        constexpr std::array kTools{
            Tool{"Move", "Move (W)", ImGuiKey_W, GizmoMode::Translate},
            Tool{"Rotate", "Rotate (E)", ImGuiKey_E, GizmoMode::Rotate},
            Tool{"Scale", "Scale (R)", ImGuiKey_R, GizmoMode::Scale},
        };
        if (enabled && Keys()) {
            for (const Tool &tool : kTools) {
                if (ImGui::IsKeyPressed(tool.key, false)) {
                    m_gizmoMode = tool.mode;
                }
            }
        }

        const ImGuiStyle &style = ImGui::GetStyle();
        float width = 0.0f;
        for (const Tool &tool : kTools) {
            width += ImGui::CalcTextSize(tool.label).x + style.FramePadding.x * 2.0f + style.ItemSpacing.x;
        }
        ImGui::SetCursorPosX(std::max(ImGui::GetCursorPosX(), (ImGui::GetWindowWidth() - width) * 0.5f));

        ImGui::BeginDisabled(!enabled);
        for (const Tool &tool : kTools) {
            const bool active = m_gizmoMode == tool.mode;
            if (active) {
                ImGui::PushStyleColor(ImGuiCol_Button, style.Colors[ImGuiCol_SliderGrab]);
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, style.Colors[ImGuiCol_SliderGrabActive]);
            }
            if (ImGui::Button(tool.label)) {
                m_gizmoMode = tool.mode;
            }
            if (active) {
                ImGui::PopStyleColor(2);
            }
            ImGui::SetItemTooltip("%s", tool.tooltip);
        }
        ImGui::EndDisabled();
    }

    void DebugUI::ShowStatusBar(const FrameStats &stats) {
        if (!m_visible || !m_showStatusBar) {
            return;
        }
        const ImVec2 displaySize = ImGui::GetIO().DisplaySize;
        const float height = StatusBarHeight();
        const ImGuiStyle &style = ImGui::GetStyle();
        ImGui::SetNextWindowPos(ImVec2(0.0f, displaySize.y - height));
        ImGui::SetNextWindowSize(ImVec2(displaySize.x, height));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(style.FramePadding.x * 1.5f, style.FramePadding.y));
        ImGui::PushStyleColor(ImGuiCol_WindowBg, style.Colors[ImGuiCol_MenuBarBg]);
        constexpr ImGuiWindowFlags kFlags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                                            ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoSavedSettings |
                                            ImGuiWindowFlags_NoBringToFrontOnFocus |
                                            ImGuiWindowFlags_NoFocusOnAppearing;
        if (ImGui::Begin("##StatusBar", nullptr, kFlags)) {
            ImGui::Text("Camera %.2f, %.2f, %.2f", stats.cameraPosition.x, stats.cameraPosition.y,
                        stats.cameraPosition.z);
            StatusDivider();
            ImGui::Text("Speed x%.2f", stats.cameraSpeedScale);
            ImGui::SetItemTooltip("Right mouse button + wheel");
            StatusDivider();
            ImGui::Text("%zu objects", stats.objectCount);
            StatusDivider();
            ImGui::TextUnformatted(stats.sceneInfo.data(), stats.sceneInfo.data() + stats.sceneInfo.size());
        }
        ImGui::End();
        ImGui::PopStyleColor();
        ImGui::PopStyleVar();
    }

    void DebugUI::ShowRendererPanel(const FrameStats &stats, render::RendererSettings &settings) {
        if (!m_visible || !m_showRenderer) {
            return;
        }
        const PanelRect column = LeftColumn();
        if (BeginPanel("Renderer", ImVec2(column.x, column.y), 0.0f, column.height, kMinPanelWidth * m_dpiScale,
                       m_leftWidth)) {
            if (ImGui::CollapsingHeader("Stats", ImGuiTreeNodeFlags_DefaultOpen) && BeginProperties("##stats")) {
                Property("Frame");
                if (stats.fps > 0.0) {
                    ImGui::Text("%.2f ms (%.1f FPS)", 1000.0 / stats.fps, stats.fps);
                } else {
                    ImGui::TextDisabled("Measuring...");
                }
                if (stats.cpuRecordMs > 0.0) {
                    Property("CPU record");
                    ImGui::Text("%.3f ms", stats.cpuRecordMs);
                }
                if (stats.gpuTotalMs > 0.0) {
                    Property("GPU");
                    ImGui::Text("%.3f ms", stats.gpuTotalMs);
                    for (const PassTime &pass : stats.gpuPasses) {
                        Property(pass.name);
                        char overlay[32]{};
                        std::format_to_n(overlay, sizeof(overlay) - 1, "{:.3f} ms", pass.ms);
                        ImGui::ProgressBar(static_cast<float>(pass.ms / stats.gpuTotalMs), ImVec2(-FLT_MIN, 0.0f),
                                           overlay);
                    }
                }
                EndProperties();
            }

            if (ImGui::CollapsingHeader("Settings", ImGuiTreeNodeFlags_DefaultOpen) && BeginProperties("##settings")) {
                Property("Draw path");
                constexpr std::array<const char *, 2> kDrawPaths{"Instanced", "Non-instanced"};
                int drawPath = static_cast<int>(settings.drawPath);
                if (ImGui::Combo("##DrawPath", &drawPath, kDrawPaths.data(), static_cast<int>(kDrawPaths.size()))) {
                    settings.drawPath = static_cast<render::DrawPath>(drawPath);
                }
                ImGui::SetItemTooltip("Shortcut: I");

                Property("VSync");
                ImGui::Checkbox("##VSync", &settings.vsync);
                ImGui::SetItemTooltip("Shortcut: V");

                Property("Lighting");
                constexpr std::array<const char *, 2> kLightingModels{"PBR", "Blinn-Phong"};
                static_assert(kLightingModels.size() == std::to_underlying(render::LightingModel::Count));
                int lightingModel = static_cast<int>(settings.lightingModel);
                if (ImGui::Combo("##Lighting", &lightingModel, kLightingModels.data(),
                                 static_cast<int>(kLightingModels.size()))) {
                    settings.lightingModel = static_cast<render::LightingModel>(lightingModel);
                }

                Property("Normal maps");
                ImGui::Checkbox("##NormalMaps", &settings.normalMapping);

                Property("Tonemapper");
                constexpr std::array<const char *, 4> kTonemappers{"None", "Reinhard", "ACES", "Uncharted 2"};
                static_assert(kTonemappers.size() == std::to_underlying(render::Tonemapper::Count));
                int tonemapper = static_cast<int>(settings.tonemapper);
                if (ImGui::Combo("##Tonemapper", &tonemapper, kTonemappers.data(),
                                 static_cast<int>(kTonemappers.size()))) {
                    settings.tonemapper = static_cast<render::Tonemapper>(tonemapper);
                }

                Property("Exposure (EV)");
                ImGui::SliderFloat("##Exposure", &settings.exposureEv, -10.0f, 10.0f, "%.1f");
                EndProperties();
            }
        }
        ImGui::End();
    }

    InspectorResult DebugUI::ShowInspector(Selection *selection) {
        InspectorResult result;
        if (!m_visible || !m_showInspector) {
            return result;
        }
        const PanelRect column = RightColumn();
        const float height = m_showEnvironment ? column.height * kInspectorHeightShare : column.height;
        if (BeginPanel("Inspector", ImVec2(column.x, column.y), 1.0f, height, kMinPanelWidth * m_dpiScale,
                       m_rightWidth)) {
            if (selection == nullptr) {
                ImGui::TextDisabled("Nothing selected");
                Hint("Left-click an object or a light to select it");
            } else {
                ImGui::PushFont(nullptr, ImGui::GetStyle().FontSizeBase * kSelectionNameScale);
                ImGui::TextUnformatted(selection->name.data(), selection->name.data() + selection->name.size());
                ImGui::PopFont();
                if (BeginProperties("##selection")) {
                    Property("Position");
                    DirectX::XMFLOAT3 &position = selection->position;
                    if (!selection->movable) {
                        ImGui::Text("%.2f, %.2f, %.2f", position.x, position.y, position.z);
                    } else if (ImGui::DragFloat3("##Position", &position.x, 0.05f, 0.0f, 0.0f, "%.2f")) {
                        result.action = SelectionAction::Moved;
                    }
                    EndProperties();
                }
                if (!selection->movable) {
                    Hint("Static: it cannot be moved");
                }
                if (selection->light != nullptr) {
                    ImGui::SeparatorText("Light");
                    result.lightColorEditEnded = EditLocalLight(*selection->light);
                }
                if (selection->movable) {
                    ImGui::Spacing();
                    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.45f, 0.16f, 0.16f, 1.0f));
                    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.58f, 0.20f, 0.20f, 1.0f));
                    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.68f, 0.23f, 0.23f, 1.0f));
                    const bool deleteClicked = ImGui::Button("Delete", ImVec2(-FLT_MIN, 0.0f));
                    ImGui::PopStyleColor(3);
                    ImGui::SetItemTooltip("Backspace");
                    if (deleteClicked || (Keys() && ImGui::IsKeyPressed(ImGuiKey_Backspace, false))) {
                        ImGui::OpenPopup("Delete?");
                    }
                    if (ImGui::BeginPopupModal("Delete?", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
                        ImGui::Text("Delete %.*s?", static_cast<int>(selection->name.size()), selection->name.data());
                        ImGui::Spacing();
                        const float halfWidth =
                            (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f;
                        const ImVec2 buttonSize(std::max(halfWidth, ImGui::GetFontSize() * kMinPopupButtonWidth), 0.0f);
                        if (ImGui::Button("Delete", buttonSize) || ImGui::IsKeyPressed(ImGuiKey_Enter, false)) {
                            result.action = SelectionAction::Delete;
                            ImGui::CloseCurrentPopup();
                        }
                        ImGui::SameLine();
                        if (ImGui::Button("Cancel", buttonSize) || ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
                            ImGui::CloseCurrentPopup();
                        }
                        ImGui::EndPopup();
                    }
                }
            }
        }
        ImGui::End();
        return result;
    }

    void DebugUI::ShowEnvironmentPanel(render::LightEnvironment &environment) {
        if (!m_visible || !m_showEnvironment) {
            return;
        }
        const PanelRect column = RightColumn();
        const float inspectorHeight = m_showInspector ? column.height * kInspectorHeightShare : 0.0f;
        if (BeginPanel("Environment", ImVec2(column.x, column.y + inspectorHeight), 1.0f,
                       column.height - inspectorHeight, kMinPanelWidth * m_dpiScale, m_rightWidth)) {
            EditEnvironment(environment);
        }
        ImGui::End();
    }

    ImDrawData *DebugUI::Render() {
        ImGui::Render();
        return ImGui::GetDrawData();
    }

    DebugUI::PanelRect DebugUI::LeftColumn() const {
        const float bottom = ImGui::GetIO().DisplaySize.y - StatusBarHeight();
        return {.x = 0.0f, .y = m_menuBarHeight, .height = bottom - m_menuBarHeight};
    }

    DebugUI::PanelRect DebugUI::RightColumn() const {
        PanelRect column = LeftColumn();
        column.x = ImGui::GetIO().DisplaySize.x;
        return column;
    }

    float DebugUI::StatusBarHeight() const {
        return m_showStatusBar ? ImGui::GetFrameHeight() : 0.0f;
    }
} // namespace ui
