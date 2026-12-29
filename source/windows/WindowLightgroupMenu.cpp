#include "pch.h"
#include "windows/UICommon.h"

namespace {
    LightGroup* panelGroup = nullptr;
}

bool WindowLightgroupMenu::Visible() { return panelGroup != nullptr; }

// group == nullptr fecha o painel
void WindowLightgroupMenu::Toggle(LightGroup* group)
{
    // o painel do mobile mostra todos os slots: qualquer tecla de grupo abre e fecha
    // no do PC, a mesma tecla fecha mesmo depois de trocar de grupo dentro do painel
    const bool close = !group || panelGroup == group || (panelGroup && (g_Settings.mobilePanel
        || (panelGroup->keybind.key == group->keybind.key && panelGroup->keybind.Mods() == group->keybind.Mods())));
    panelGroup = close ? nullptr : group;
    Menu::SetControllerCursor(panelGroup != nullptr || WindowController::IsOpen());
}

void WindowLightgroupMenu::Draw()
{
    if (!panelGroup) return;

    Vehicle* vehicle = Vehicles::Target();
    GroupState* state = vehicle ? vehicle->State(panelGroup) : nullptr;
    if (!state)
    {
        WindowLightgroupMenu::Toggle(panelGroup);
        return;
    }
    LightGroup& g = *panelGroup;

    if (g_Settings.mobilePanel)
    {
        if (!WindowMobilePanel::Draw(*vehicle))
        {
            WindowLightgroupMenu::Toggle(nullptr);
            Config::SaveSettings();
        }
        return;
    }

    bool stay = true;
    const ImVec2 display = ImGui::GetIO().DisplaySize;
    ImGui::SetNextWindowPos(ImVec2(display.x * 0.5f, display.y * 0.72f), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    char title[128];
    std::snprintf(title, sizeof(title), "%s###grouppanel", g.name.c_str());
    LightGroup* chosen = nullptr;
    if (ImGui::Begin(title, &stay, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoCollapse))
    {
        const ImVec2 size(ImGui::GetFontSize() * 9.0f, ImGui::GetFontSize() * 2.1f);

        // troca de grupo: dois por linha; bolinha verde = ligado
        auto& groups = LightGroups::Get(vehicle->model);
        if (groups.size() > 1)
        {
            for (int i = 0; i < (int)groups.size(); i++)
            {
                LightGroup* other = groups[i].get();
                const GroupState* s = vehicle->State(other);
                if (!s) continue;
                if (i % 2) ImGui::SameLine();
                ImGui::PushID(i);
                const bool selected = other == panelGroup;
                if (selected) ImGui::PushStyleColor(ImGuiCol_Button, IM_COL32(40, 110, 235, 255));
                const std::string name = std::to_string(i + 1) + ". " + other->name;
                if (ImGui::Button(name.c_str(), ImVec2(size.x, ImGui::GetFrameHeight()))) chosen = other;
                if (selected) ImGui::PopStyleColor();
                if (s->lightsOn)
                {
                    const float r = ImGui::GetFontSize() * 0.22f;
                    ImGui::GetWindowDrawList()->AddCircleFilled(ImVec2(ImGui::GetItemRectMax().x - r * 2.5f,
                        (ImGui::GetItemRectMin().y + ImGui::GetItemRectMax().y) * 0.5f), r, IM_COL32(80, 230, 110, 255));
                }
                ImGui::PopID();
            }
            ImGui::Separator();
        }

        if (Widgets::BigButton(state->lightsOn ? "ON" : "OFF", state->lightsOn, IM_COL32(40, 110, 235, 255), size))
            state->lightsOn = !state->lightsOn;
        ImGui::SameLine();
        char label[64];
        const int count = (int)g.patternCycleSteps.size();
        std::snprintf(label, sizeof(label), "Pattern %d/%d", count ? state->patternLoop.index + 1 : 0, count);
        if (ImGui::Button(label, size)) vehicle->NextPattern(&g);

        ImGui::TextDisabled("%s   |   %s %d", state->pattern.empty() ? "-" : state->pattern.c_str(),
            TR("passo", "step"), state->stepNumber + 1);
        Widgets::Toggle(TR("Pausar", "Pause"), &state->paused);
        WindowEditingOptions::AutoPatternToggle();
        if (ImGui::Button(TR("Painel mobile", "Mobile panel")))
        {
            g_Settings.mobilePanel = true;
            Config::SaveSettings();
        }
    }
    ImGui::End();
    if (!stay) WindowLightgroupMenu::Toggle(panelGroup);
    else if (chosen) panelGroup = chosen;
}

