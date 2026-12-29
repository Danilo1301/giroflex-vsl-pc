#include "pch.h"
#include "MobileUI.h"
#include "windows/UICommon.h"

#include "Config.h"
#include "Vehicle.h"
#include "menu/Menu.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

// "Painel de luzes" do mobile (windows/WindowPanel.cpp): 5 colunas (um slot em cada) com
// ligar/desligar, pattern, step (clique trava) e Manual/Auto. Mesmas medidas e cores.
namespace {

    const int SLOTS = 5;
    const float MARGIN = 4.0f, BUTTON = 60.0f, SMALL_H = 30.0f, BIG_H = 50.0f;
    const float STEP_X = 58.0f;                       // distancia entre colunas (elas se sobrepoem)
    const float COLUMN_W = MARGIN + BUTTON + MARGIN;
    const float COLUMN_H = MARGIN + SMALL_H + MARGIN + BIG_H + MARGIN + BIG_H + MARGIN + SMALL_H + MARGIN;
    const float TOP = 34.0f;                          // altura do "Fechar" acima do painel
    const float WIDTH = STEP_X * (SLOTS - 1) + COLUMN_W;

    const ImU32 BACKGROUND = IM_COL32(45, 45, 45, 255), OFF = IM_COL32(70, 70, 70, 255),
        LIGHT = IM_COL32(109, 132, 91, 255), DARK = IM_COL32(127, 127, 127, 255),
        PRESSED = IM_COL32(46, 55, 68, 255), CLOSE = IM_COL32(191, 94, 87, 255);

    // caixa com texto; hitWidth = parte que nao fica por baixo da coluna seguinte
    bool Button(ImDrawList* draw, const char* id, ImVec2 at, ImVec2 size, float hitWidth, ImU32 color,
        const std::string& text)
    {
        const float u = Mobile::Unit();
        ImGui::SetCursorScreenPos(at);
        const bool clicked = ImGui::InvisibleButton(id, ImVec2(hitWidth, size.y));
        const ImVec2 end(at.x + size.x, at.y + size.y);
        draw->AddRectFilled(at, end, ImGui::IsItemActive() ? PRESSED : color);
        if (ImGui::IsItemHovered())
            draw->AddRect(at, ImVec2(at.x + hitWidth, end.y), IM_COL32(255, 255, 255, 150), 0.0f, 0, 1.5f);

        ImFont* font = Menu::mobile ? Menu::mobile : ImGui::GetFont();
        const float fontSize = 16.0f * u;
        const ImVec2 extent = font->CalcTextSizeA(fontSize, FLT_MAX, 0.0f, text.c_str());
        draw->AddText(font, fontSize, ImVec2(std::floor(at.x + (size.x - extent.x) * 0.5f),
            std::floor(at.y + (size.y - extent.y) * 0.5f)), IM_COL32_WHITE, text.c_str());
        return clicked;
    }
}

bool WindowMobilePanel::Draw(Vehicle& vehicle)
{
    const float u = Mobile::Unit();
    const ImVec2 display = ImGui::GetIO().DisplaySize;
    const ImVec2 size(std::floor(WIDTH * u), std::floor((TOP + COLUMN_H) * u));

    // posicao do mobile (10, 200) ate o jogador arrastar
    float x = g_Settings.mobilePanelX, y = g_Settings.mobilePanelY;
    if (x < 0.0f) { x = 10.0f; y = 200.0f - TOP; }
    const ImVec2 pos(std::floor(Clamp(x * u, 0.0f, std::max(0.0f, display.x - size.x))),
        std::floor(Clamp(y * u, 0.0f, std::max(0.0f, display.y - size.y))));

    bool stay = true;
    ImGui::SetNextWindowPos(pos);
    ImGui::SetNextWindowSize(size);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, ImVec2(1, 1));
    const bool open = ImGui::Begin("##mobilepanel", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove
        | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoNav
        | ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::PopStyleVar(3);
    if (!open) { ImGui::End(); return true; }

    ImDrawList* draw = ImGui::GetWindowDrawList();

    // arrastar pelo fundo do painel
    ImGui::SetCursorScreenPos(ImVec2(pos.x, pos.y + TOP * u));
    ImGui::SetNextItemAllowOverlap();
    ImGui::InvisibleButton("drag", ImVec2(size.x, COLUMN_H * u));
    if (ImGui::IsItemActive())
    {
        const ImVec2 delta = ImGui::GetIO().MouseDelta;
        if (delta.x != 0.0f || delta.y != 0.0f)
        {
            g_Settings.mobilePanelX = std::max(0.0f, (pos.x + delta.x) / u);
            g_Settings.mobilePanelY = std::max(0.0f, (pos.y + delta.y) / u);
        }
    }

    auto& groups = LightGroups::Get(vehicle.model);
    for (int slot = 0; slot < SLOTS; slot++)
    {
        // os grupos do slot mudam juntos; o primeiro define o que aparece
        std::vector<std::pair<LightGroup*, GroupState*>> in;
        for (auto& g : groups)
            if (g->lightSlot == slot)
                if (GroupState* s = vehicle.State(g.get())) in.push_back({ g.get(), s });
        GroupState* first = in.empty() ? nullptr : in.front().second;

        ImGui::PushID(slot);
        const ImVec2 column(pos.x + STEP_X * slot * u, pos.y + TOP * u);
        draw->AddRectFilled(column, ImVec2(column.x + COLUMN_W * u, column.y + COLUMN_H * u), BACKGROUND);

        const float hit = (slot == SLOTS - 1 ? BUTTON : STEP_X - MARGIN) * u;
        const ImVec2 shortBox(BUTTON * u, SMALL_H * u), tallBox(BUTTON * u, BIG_H * u);
        ImVec2 at(column.x + MARGIN * u, column.y + MARGIN * u);

        // ON / OFF
        const bool on = first && first->lightsOn;
        if (Button(draw, "on", at, shortBox, hit, on ? LIGHT : OFF, first ? (on ? "ON" : "OFF") : "-") && first)
            for (auto& it : in) it.second->lightsOn = !on;
        at.y += (SMALL_H + MARGIN) * u;

        // pattern: proximo
        if (Button(draw, "pattern", at, tallBox, hit, LIGHT,
            std::to_string(first ? first->patternLoop.index : 0)) && first)
        {
            const int next = first->patternLoop.index + 1;
            for (auto& it : in)
            {
                const int count = (int)it.first->patternCycleSteps.size();
                it.second->patternLoop.index = next < count ? next : 0;
                it.second->patternLoop.time = 0;
                it.second->stepLoop.Reset();
            }
        }
        at.y += (BIG_H + MARGIN) * u;

        // step: trava / destrava o slot
        if (Button(draw, "step", at, tallBox, hit, LIGHT, std::to_string(first ? first->stepNumber : 0)) && first)
        {
            const bool locked = !first->paused;
            for (auto& it : in) it.second->paused = locked;
        }
        at.y += (BIG_H + MARGIN) * u;

        // Manual / Auto: a troca automatica vale para todos os grupos (opcao geral)
        const bool manual = first && (first->paused || !g_Settings.patternAutoSwitch);
        if (Button(draw, "mode", at, shortBox, hit, DARK, first ? (manual ? "Manual" : "Auto") : "-") && first)
        {
            g_Settings.patternAutoSwitch = manual;
            if (manual)
                for (auto& it : in) it.second->paused = false;
        }
        ImGui::PopID();
    }

    // "Fechar" em cima da ultima coluna, como no mobile; "PC" volta ao painel do PC
    const ImVec2 closeSize(BUTTON * u, SMALL_H * u);
    if (Button(draw, "close", ImVec2(pos.x + STEP_X * (SLOTS - 1) * u, pos.y), closeSize, closeSize.x, CLOSE,
        TR("Fechar", "Close")))
        stay = false;
    if (Button(draw, "pc", pos, ImVec2(40.0f * u, SMALL_H * u), 40.0f * u, OFF, "PC"))
    {
        g_Settings.mobilePanel = false;
        Config::SaveSettings();
    }

    ImGui::End();
    return stay;
}

