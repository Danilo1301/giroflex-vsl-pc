#include "pch.h"
#include "windows/UICommon.h"

namespace {
    bool selectedPoints[64] = {};
    int whiteIndex = 0;
    bool invertX = false, invertY = false;
}

void WindowWhiteCorona::Section(Vehicle* vehicle, LightGroup& g, Point& p)
{
    Widgets::Toggle(TR("Cor branca propria", "Own white color"), &p.useCustomWhiteColor);
    if (p.useCustomWhiteColor)
        Widgets::Color(TR("Cor do ponto branco", "White point color"), p.customWhiteColor, g_Settings.presetsWhite, true);

    bool layout = false;
    layout |= ImGui::SliderInt(TR("Quantidade", "Count"), &p.whiteCount, 1, 100);
    ImGui::SliderFloat(TR("Tamanho (multiplicador)", "Size (multiplier)"), &p.whiteScale, 0.0f, 3.0f, "%.2f");
    layout |= Widgets::Choice(TR("Eixo", "Axis"), &p.whiteAxis,
        { TR("Horizontal (X)", "Horizontal (X)"), TR("Vertical (Z)", "Vertical (Z)"), TR("Frontal (Y)", "Depth (Y)") });
    layout |= ImGui::DragFloat(TR("Distancia", "Spacing"), &p.whiteDistance, 0.002f, 0.0f, 2.0f, "%.3f");
    layout |= ImGui::SliderFloat(TR("Rotacao", "Rotation"), &p.whiteRotation, -180.0f, 180.0f, "%.0f deg");
    layout |= ImGui::SliderFloat(TR("Rotacao X", "Rotation X"), &p.whiteRotationX, -180.0f, 180.0f, "%.0f deg");
    layout |= ImGui::SliderInt(TR("Linhas", "Lines"), &p.whiteLineCount, 1, 20);
    layout |= ImGui::DragFloat(TR("Espaco entre linhas", "Line spacing"), &p.whiteLineSpacing, 0.002f, 0.0f, 2.0f, "%.3f");
    layout |= Widgets::Choice(TR("Inclinacao", "Inclination"), &p.whiteLineInclination,
        { TR("Nenhuma", "None"), TR("Frontal (Y)", "Depth (Y)"), TR("Lados (X)", "Sides (X)") });
    layout |= ImGui::SliderFloat(TR("Distancia da inclinacao", "Inclination distance"),
        &p.whiteLineInclinationDist, -2.0f, 2.0f, "%.2f");
    if (layout) p.ApplyWhiteLayout();

    if (!p.whiteOffsets.empty())
    {
        whiteIndex = Clamp(whiteIndex, 0, (int)p.whiteOffsets.size() - 1);
        int shown = whiteIndex + 1;
        if (ImGui::SliderInt(TR("Selecionar ponto branco", "Select white point"), &shown, 1, (int)p.whiteOffsets.size()))
            whiteIndex = shown - 1;
        ImGui::DragFloat3(TR("Mover ponto branco", "Move white point"), &p.whiteOffsets[whiteIndex].x, 0.002f,
            -5.0f, 5.0f, "%.3f");
    }

    Widgets::Section(TR("Padronizar / sincronizar", "Standardize / sync"));
    ImGui::TextDisabled("%s", TR("Marque os pontos que vao receber este layout:", "Tick the points that get this layout:"));
    for (int i = 0; i < (int)g.points.size() && i < 64; i++)
    {
        if (i % 8) ImGui::SameLine();
        ImGui::PushID(i);
        ImGui::Checkbox(std::to_string(i + 1).c_str(), &selectedPoints[i]);
        ImGui::PopID();
    }
    Widgets::Toggle(TR("Inverter X", "Invert X"), &invertX);
    ImGui::SameLine();
    Widgets::Toggle(TR("Inverter Y", "Invert Y"), &invertY);
    if (ImGui::Button(TR("Padronizar pontos brancos", "Apply to ticked points")))
    {
        int n = 0;
        for (int i = 0; i < (int)g.points.size() && i < 64; i++)
            if (selectedPoints[i] && g.points[i].get() != &p)
            {
                g.points[i]->CopyWhiteLayoutFrom(p, invertX, invertY);
                n++;
            }
        TipMessage::Add(std::string(TR("Pontos atualizados: ", "Points updated: ")) + std::to_string(n));
    }

    static std::set<std::string> targets;
    ImGui::TextDisabled("%s", TR("Sincronizar com outros grupos:", "Sync to other groups:"));
    auto& groups = LightGroups::Get(vehicle->model);
    for (int i = 0; i < (int)groups.size(); i++)
    {
        if (groups[i].get() == &g) continue;
        ImGui::PushID(1000 + i);
        bool on = targets.count(groups[i]->name) != 0;
        if (ImGui::Checkbox(groups[i]->name.c_str(), &on))
        {
            if (on) targets.insert(groups[i]->name);
            else targets.erase(groups[i]->name);
        }
        ImGui::PopID();
    }
    if (ImGui::Button(TR("Sincronizar entre grupos", "Sync across groups")))
    {
        int n = 0;
        for (auto& other : groups)
        {
            if (other.get() == &g || !targets.count(other->name)) continue;
            for (auto& point : other->points) { point->CopyWhiteLayoutFrom(p, invertX, invertY); n++; }
        }
        TipMessage::Add(std::string(TR("Pontos atualizados: ", "Points updated: ")) + std::to_string(n));
    }
}

