#include "pch.h"
#include "menu/item/Widgets.h"
#include "menu/Menu.h"
#include "input/Input.h"
#include "imgui_internal.h"

namespace Widgets {

ImU32 ToU32(const CRGBA& c, int alpha) { return IM_COL32(c.r, c.g, c.b, alpha); }

bool Color(const char* label, CRGBA& color, std::vector<CRGBA>& presets, bool alpha)
{
    bool changed = false;
    ImGui::PushID(label);

    ImVec4 value(color.r / 255.0f, color.g / 255.0f, color.b / 255.0f, color.a / 255.0f);
    const float h = ImGui::GetFrameHeight();
    if (ImGui::ColorButton("##button", value, ImGuiColorEditFlags_NoAlpha | ImGuiColorEditFlags_NoTooltip,
        ImVec2(h * 2.2f, h)))
        ImGui::OpenPopup("picker");
    ImGui::SameLine();
    ImGui::TextUnformatted(label, ImGui::FindRenderedTextEnd(label));

    if (ImGui::BeginPopup("picker"))
    {
        float rgba[4] = { value.x, value.y, value.z, value.w };
        ImGuiColorEditFlags flags = ImGuiColorEditFlags_PickerHueWheel | ImGuiColorEditFlags_DisplayRGB
            | (alpha ? ImGuiColorEditFlags_AlphaBar : ImGuiColorEditFlags_NoAlpha);
        ImGui::SetNextItemWidth(h * 9.0f);
        if (ImGui::ColorPicker4("##picker", rgba, flags))
        {
            color = CRGBA((unsigned char)(rgba[0] * 255.0f + 0.5f), (unsigned char)(rgba[1] * 255.0f + 0.5f),
                (unsigned char)(rgba[2] * 255.0f + 0.5f), (unsigned char)(rgba[3] * 255.0f + 0.5f));
            changed = true;
        }
        ImGui::TextDisabled("%s", TR("Presets (clique direito grava)", "Presets (right click stores)"));
        for (int i = 0; i < (int)presets.size(); i++)
        {
            ImGui::PushID(i);
            const CRGBA& p = presets[i];
            if (i % 7) ImGui::SameLine();
            if (ImGui::ColorButton("##preset", ImVec4(p.r / 255.0f, p.g / 255.0f, p.b / 255.0f, 1.0f),
                ImGuiColorEditFlags_NoTooltip, ImVec2(h, h)))
            {
                const unsigned char a = color.a;
                color = p;
                color.a = a ? a : 255;
                changed = true;
            }
            if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) presets[i] = color;
            ImGui::PopID();
        }
        ImGui::EndPopup();
    }

    ImGui::PopID();
    return changed;
}

}
