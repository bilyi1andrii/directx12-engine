#include "ui/Properties.h"

#include <cfloat>

#include <imgui.h>

namespace ui {
    namespace {
        constexpr float kLabelWidthInFontSizes = 7.0f;
    } // namespace

    bool BeginProperties(const char *id) {
        if (!ImGui::BeginTable(id, 2, ImGuiTableFlags_SizingFixedFit)) {
            return false;
        }
        ImGui::TableSetupColumn("Label", ImGuiTableColumnFlags_WidthFixed,
                                ImGui::GetFontSize() * kLabelWidthInFontSizes);
        ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch);
        return true;
    }

    void EndProperties() {
        ImGui::EndTable();
    }

    void Property(std::string_view label) {
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(label.data(), label.data() + label.size());
        ImGui::TableNextColumn();
        ImGui::SetNextItemWidth(-FLT_MIN);
    }

    void Hint(const char *text) {
        ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
        ImGui::TextWrapped("%s", text);
        ImGui::PopStyleColor();
    }
} // namespace ui
