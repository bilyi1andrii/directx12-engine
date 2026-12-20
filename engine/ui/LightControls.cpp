#include "ui/LightControls.h"

#include <algorithm>

#include <imgui.h>

#include "ui/Properties.h"

namespace ui {
    void EditEnvironment(render::LightEnvironment &environment) {
        if (ImGui::CollapsingHeader("Ambient and specular", ImGuiTreeNodeFlags_DefaultOpen) &&
            BeginProperties("##ambient")) {
            Property("Ambient colour");
            ImGui::ColorEdit3("##AmbientColour", &environment.ambientColor.x);
            Property("Ambient strength");
            ImGui::SliderFloat("##AmbientStrength", &environment.ambientStrength, 0.0f, 1.0f, "%.2f");
            Property("Specular colour");
            ImGui::ColorEdit3("##SpecularColour", &environment.specularColor.x);
            ImGui::SetItemTooltip("Blinn-Phong only");
            Property("Shininess");
            ImGui::SliderFloat("##Shininess", &environment.shininess, 1.0f, 512.0f, "%.0f",
                               ImGuiSliderFlags_Logarithmic);
            ImGui::SetItemTooltip("Blinn-Phong only");
            EndProperties();
        }

        if (ImGui::CollapsingHeader("Directional light", ImGuiTreeNodeFlags_DefaultOpen) &&
            BeginProperties("##directional")) {
            render::DirectionalLight &directional = environment.directional;
            Property("Enabled");
            ImGui::Checkbox("##DirectionalEnabled", &directional.enabled);
            Property("Direction");
            // any length, normalized when packed
            ImGui::DragFloat3("##Direction", &directional.direction.x, 0.01f, -1.0f, 1.0f, "%.2f");
            Property("Colour");
            ImGui::ColorEdit3("##DirectionalColour", &directional.color.x);
            Property("Strength");
            ImGui::SliderFloat("##DirectionalStrength", &directional.strength, 0.0f, 5.0f, "%.2f");
            EndProperties();
        }
    }

    bool EditLocalLight(render::LocalLight &light) {
        bool colorEditEnded = false;
        if (BeginProperties("##light")) {
            Property("Enabled");
            ImGui::Checkbox("##LightEnabled", &light.enabled);
            Property("Colour");
            ImGui::ColorEdit3("##LightColour", &light.color.x);
            colorEditEnded = ImGui::IsItemDeactivatedAfterEdit();
            Property("Strength");
            ImGui::SliderFloat("##LightStrength", &light.strength, 0.0f, 10.0f, "%.2f");
            Property("Attenuation");
            ImGui::DragFloat3("##Attenuation", &light.attenuation.x, 0.001f, 0.0f, 10.0f, "%.4f");
            ImGui::SetItemTooltip("Constant, linear, quadratic");
            if (light.type == render::LightType::Spot) {
                Property("Inner angle");
                if (ImGui::SliderFloat("##InnerAngle", &light.innerAngleDegrees, 0.0f, 90.0f, "%.1f deg")) {
                    // keep inner <= outer
                    light.outerAngleDegrees = std::max(light.outerAngleDegrees, light.innerAngleDegrees);
                }
                Property("Outer angle");
                if (ImGui::SliderFloat("##OuterAngle", &light.outerAngleDegrees, 0.0f, 90.0f, "%.1f deg")) {
                    light.innerAngleDegrees = std::min(light.innerAngleDegrees, light.outerAngleDegrees);
                }
            }
            EndProperties();
        }
        Hint(light.type == render::LightType::Spot ? "Move it with the gizmo (W); turn it with Rotate (E)"
                                                   : "Move it with the gizmo (W)");
        return colorEditEnded;
    }
} // namespace ui
