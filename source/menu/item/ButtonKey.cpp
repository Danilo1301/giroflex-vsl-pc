#include "pch.h"
#include "menu/item/Widgets.h"
#include "menu/Menu.h"
#include "input/Input.h"
#include "imgui_internal.h"

namespace Widgets {

bool KeyButton(const char* label, int* key, int* mods)
{
    static ImGuiID waiting = 0;
    bool changed = false;
    ImGui::PushID(label);
    const ImGuiID id = ImGui::GetID("key");
    const std::string text = waiting == id ? TR("pressione... (Esc limpa)", "press... (Esc clears)")
        : Input::Name(*key, *mods);
    if (ImGui::Button((text + "##key").c_str(), ImVec2(ImGui::GetFontSize() * 11.0f, 0))) waiting = id;
    else if (waiting == id)
    {
        if (const int captured = Input::CaptureKey())
        {
            if (captured == VK_ESCAPE) { *key = 0; if (mods) *mods = 0; }
            else { *key = captured; *mods = Input::Mods(); }
            waiting = 0;
            changed = true;
        }
    }
    ImGui::SameLine();
    ImGui::TextUnformatted(label);
    ImGui::PopID();
    return changed;
}

}
