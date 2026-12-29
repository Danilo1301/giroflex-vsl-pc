#include "pch.h"
#include "menu/item/Widgets.h"
#include "menu/Menu.h"
#include "input/Input.h"
#include "imgui_internal.h"

namespace Widgets {

bool BigButton(const char* label, bool active, ImU32 color, const ImVec2& size)
{
    if (active)
    {
        ImGui::PushStyleColor(ImGuiCol_Button, color);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, color);
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, color);
    }
    const bool clicked = ImGui::Button(label, size);
    if (active) ImGui::PopStyleColor(3);
    else
    {
        // faixa colorida indicando a funcao
        const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
        ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(a.x + 8, b.y - 4), ImVec2(b.x - 8, b.y - 2), color, 2.0f);
    }
    return clicked;
}

bool DangerButton(const char* label, const ImVec2& size)
{
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.55f, 0.14f, 0.18f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.75f, 0.18f, 0.22f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.88f, 0.22f, 0.26f, 1.0f));
    const bool clicked = ImGui::Button(label, size);
    ImGui::PopStyleColor(3);
    return clicked;
}

bool ConfirmPopup(const char* id, const char* message)
{
    bool yes = false;
    if (ImGui::BeginPopupModal(id, nullptr, ImGuiWindowFlags_AlwaysAutoResize))
    {
        ImGui::TextUnformatted(message);
        ImGui::Spacing();
        if (DangerButton(TR("Sim", "Yes"), ImVec2(120, 0))) { yes = true; ImGui::CloseCurrentPopup(); }
        ImGui::SameLine();
        if (ImGui::Button(TR("Cancelar", "Cancel"), ImVec2(120, 0))) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
    return yes;
}

}
