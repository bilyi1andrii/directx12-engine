#include "ui/EditorTheme.h"

#include <array>
#include <filesystem>
#include <string>
#include <system_error>

#include <Windows.h>
#include <imgui.h>

#include "core/Utf8.h"

namespace ui {
    namespace {
        constexpr float kFontSize = 16.0f;

        constexpr ImVec4 Grey(float value, float alpha = 1.0f) {
            return {value, value, value, alpha};
        }

        constexpr ImVec4 kAccent{0.26f, 0.56f, 0.96f, 1.0f};

        constexpr ImVec4 WithAlpha(ImVec4 color, float alpha) {
            return {color.x, color.y, color.z, alpha};
        }

        void SetColors(ImGuiStyle &style) {
            ImVec4 *colors = style.Colors;
            colors[ImGuiCol_Text] = Grey(0.92f);
            colors[ImGuiCol_TextDisabled] = Grey(0.52f);
            colors[ImGuiCol_WindowBg] = Grey(0.13f, 0.97f);
            colors[ImGuiCol_ChildBg] = Grey(0.0f, 0.0f);
            colors[ImGuiCol_PopupBg] = Grey(0.11f, 0.98f);
            colors[ImGuiCol_Border] = Grey(0.22f);
            colors[ImGuiCol_BorderShadow] = Grey(0.0f, 0.0f);
            colors[ImGuiCol_FrameBg] = Grey(0.19f);
            colors[ImGuiCol_FrameBgHovered] = Grey(0.24f);
            colors[ImGuiCol_FrameBgActive] = Grey(0.28f);
            colors[ImGuiCol_TitleBg] = Grey(0.09f);
            colors[ImGuiCol_TitleBgActive] = Grey(0.09f);
            colors[ImGuiCol_TitleBgCollapsed] = Grey(0.09f);
            colors[ImGuiCol_MenuBarBg] = Grey(0.09f);
            colors[ImGuiCol_ScrollbarBg] = Grey(0.0f, 0.0f);
            colors[ImGuiCol_ScrollbarGrab] = Grey(0.28f);
            colors[ImGuiCol_ScrollbarGrabHovered] = Grey(0.34f);
            colors[ImGuiCol_ScrollbarGrabActive] = Grey(0.40f);
            colors[ImGuiCol_CheckMark] = kAccent;
            colors[ImGuiCol_SliderGrab] = WithAlpha(kAccent, 0.80f);
            colors[ImGuiCol_SliderGrabActive] = kAccent;
            colors[ImGuiCol_Button] = Grey(0.22f);
            colors[ImGuiCol_ButtonHovered] = Grey(0.28f);
            colors[ImGuiCol_ButtonActive] = Grey(0.33f);
            colors[ImGuiCol_Header] = Grey(0.20f);
            colors[ImGuiCol_HeaderHovered] = Grey(0.25f);
            colors[ImGuiCol_HeaderActive] = Grey(0.29f);
            colors[ImGuiCol_Separator] = Grey(0.22f);
            colors[ImGuiCol_SeparatorHovered] = WithAlpha(kAccent, 0.60f);
            colors[ImGuiCol_SeparatorActive] = kAccent;
            colors[ImGuiCol_ResizeGrip] = Grey(0.0f, 0.0f);
            colors[ImGuiCol_ResizeGripHovered] = WithAlpha(kAccent, 0.60f);
            colors[ImGuiCol_ResizeGripActive] = kAccent;
            colors[ImGuiCol_PlotHistogram] = WithAlpha(kAccent, 0.75f);
            colors[ImGuiCol_PlotHistogramHovered] = kAccent;
            colors[ImGuiCol_TableRowBg] = Grey(0.0f, 0.0f);
            colors[ImGuiCol_TableRowBgAlt] = Grey(1.0f, 0.03f);
            colors[ImGuiCol_TableBorderLight] = Grey(0.20f);
            colors[ImGuiCol_TableBorderStrong] = Grey(0.22f);
            colors[ImGuiCol_TextSelectedBg] = WithAlpha(kAccent, 0.35f);
            colors[ImGuiCol_ModalWindowDimBg] = Grey(0.0f, 0.55f);
        }

        void SetSizes(ImGuiStyle &style) {
            style.WindowPadding = {10.0f, 8.0f};
            style.FramePadding = {8.0f, 4.0f};
            style.ItemSpacing = {8.0f, 6.0f};
            style.ItemInnerSpacing = {6.0f, 4.0f};
            style.CellPadding = {6.0f, 3.0f};
            style.IndentSpacing = 14.0f;
            style.ScrollbarSize = 12.0f;
            style.GrabMinSize = 10.0f;
            style.WindowRounding = 0.0f;
            style.ChildRounding = 4.0f;
            style.FrameRounding = 4.0f;
            style.PopupRounding = 4.0f;
            style.GrabRounding = 4.0f;
            style.ScrollbarRounding = 6.0f;
            style.TabRounding = 4.0f;
            style.WindowBorderSize = 1.0f;
            style.PopupBorderSize = 1.0f;
            style.FrameBorderSize = 0.0f;
            style.WindowTitleAlign = {0.0f, 0.5f};
            style.WindowMenuButtonPosition = ImGuiDir_None;
            style.SeparatorTextBorderSize = 1.0f;
            style.DisplaySafeAreaPadding = {0.0f, 0.0f};
        }

        std::filesystem::path SegoeUiPath() {
            std::array<wchar_t, MAX_PATH> windows{};
            const UINT length = ::GetWindowsDirectoryW(windows.data(), static_cast<UINT>(windows.size()));
            if (length == 0 || length >= windows.size()) {
                return {};
            }
            return std::filesystem::path(windows.data()) / L"Fonts" / L"segoeui.ttf";
        }
    } // namespace

    void ApplyEditorStyle(float dpiScale) {
        ImGuiStyle style;
        ImGui::StyleColorsDark(&style);
        SetColors(style);
        SetSizes(style);
        style.ScaleAllSizes(dpiScale);
        style.FontSizeBase = kFontSize;
        style.FontScaleDpi = dpiScale;
        ImGui::GetStyle() = style;
    }

    void LoadEditorFont() {
        ImFontAtlas &fonts = *ImGui::GetIO().Fonts;
        const std::filesystem::path path = SegoeUiPath();
        std::error_code ec;
        if (!path.empty() && std::filesystem::is_regular_file(path, ec) &&
            fonts.AddFontFromFileTTF(core::ToUtf8(path.wstring()).c_str(), kFontSize) != nullptr) {
            return;
        }
        fonts.AddFontDefault();
    }
} // namespace ui
