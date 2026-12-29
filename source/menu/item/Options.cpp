#include "pch.h"
#include "menu/item/Widgets.h"
#include "menu/Menu.h"
#include "input/Input.h"
#include "imgui_internal.h"

namespace Widgets {

bool Choice(const char* label, int* value, const std::vector<std::string>& items)
{
    bool changed = false;
    const char* preview = *value >= 0 && *value < (int)items.size() ? items[*value].c_str() : "?";
    if (ImGui::BeginCombo(label, preview))
    {
        for (int i = 0; i < (int)items.size(); i++)
        {
            ImGui::PushID(i);
            if (ImGui::Selectable(items[i].c_str(), i == *value)) { *value = i; changed = true; }
            if (i == *value) ImGui::SetItemDefaultFocus();
            ImGui::PopID();
        }
        ImGui::EndCombo();
    }
    return changed;
}

}
