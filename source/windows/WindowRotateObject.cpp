#include "pch.h"
#include "windows/UICommon.h"

namespace {
    float WrapAngle(float a)
    {
        while (a > PI_F) a -= 2.0f * PI_F;
        while (a < -PI_F) a += 2.0f * PI_F;
        return a;
    }
    void RotatorList(LightGroupList& groups)
    {
        int count = 0;
        for (int gi = 0; gi < (int)groups.size(); gi++)
        {
            LightGroup& g = *groups[gi];
            for (int i = 0; i < (int)g.points.size(); i++)
            {
                const LightGroupRotateObject& o = g.points[i]->rotateObject;
                if (o.object.empty() || o.object == "[none]") continue;

                char label[200];
                std::snprintf(label, sizeof(label), "%s - %s %d:  %s  (%.1f)##r%d_%d", g.name.c_str(),
                    TR("ponto", "point"), i + 1, o.object.c_str(), o.speed, gi, i);
                if (ImGui::Selectable(label, g_Editor.group == &g && g_Editor.point == i))
                {
                    g_Editor.group = &g;
                    g_Editor.point = i;
                }
                count++;
            }
        }
        if (!count)
            ImGui::TextWrapped("%s", TR("Nenhum ainda. Escolha um ponto abaixo e o objeto que gira.",
                "None yet. Pick a point below and the object that rotates."));
    }
    void RotatorSettings(Vehicle* vehicle, LightGroupList& groups, Point& p)
    {
        LightGroupRotateObject& o = p.rotateObject;
        const bool none = o.object.empty() || o.object == "[none]";

        if (ImGui::BeginCombo(TR("Objeto que gira", "Rotating object"), none ? "[none]" : o.object.c_str()))
        {
            if (ImGui::Selectable("[none]", none)) o.object.clear();
            for (const std::string& name : vehicle->FrameNames())
                if (ImGui::Selectable(name.c_str(), SameText(name, o.object))) { o.object = name; o.rotate = true; }
            ImGui::EndCombo();
        }
        if (o.object.empty() || o.object == "[none]") return;

        if (!vehicle->FindFrame(o.object))
            ImGui::TextWrapped("%s", TR("Este objeto nao existe no modelo desta viatura.",
                "This object is not in this vehicle's model."));

        Widgets::Toggle(TR("Girar", "Rotate"), &o.rotate);
        ImGui::SliderFloat(TR("Velocidade", "Speed"), &o.speed, -100.0f, 100.0f, "%.1f");
        int axis = (int)o.axis;
        if (Widgets::Choice(TR("Eixo##rot", "Axis##rot"), &axis, { "X", "Y", "Z" })) o.axis = (eRotateObjectAxis)axis;
        int mode = (int)o.mode;
        if (Widgets::Choice(TR("Modo", "Mode"), &mode, { TR("Continuo", "Continuous"), TR("Vai e volta", "Oscillate") }))
            o.mode = (eRotateMode)mode;
        if (o.mode == eRotateMode::OSCILLATE)
            ImGui::SliderFloat(TR("Angulo do vai e volta", "Oscillation angle"), &o.oscillationAngle, 5.0f, 180.0f, "%.0f deg");
        Widgets::Toggle(TR("Girar sempre (mesmo desligado)", "Always rotate"), &o.rotateAlways);

        Widgets::Section(TR("Direcao da luz (Direction fix)", "Light direction (Direction fix)"));
        ImGui::SliderFloat("Direction fix", &o.directionFix, -PI_F, PI_F, "%.2f rad");
        if (ImGui::Button("-90")) o.directionFix = WrapAngle(o.directionFix - PI_F / 2);
        ImGui::SameLine();
        if (ImGui::Button("+90")) o.directionFix = WrapAngle(o.directionFix + PI_F / 2);
        ImGui::SameLine();
        if (ImGui::Button("180")) o.directionFix = WrapAngle(o.directionFix + PI_F);
        ImGui::SameLine();
        if (ImGui::Button(TR("Zerar", "Reset"))) o.directionFix = 0.0f;
        ImGui::TextWrapped("%s", TR("A corona acende quando essa direcao aponta para a camera (pontos verdes).",
            "The corona lights when this direction faces the camera (green dots)."));

        int shared = 0;
        for (auto& g : groups)
            for (auto& other : g->points)
                if (SameText(other->rotateObject.object, o.object)) shared++;
        if (shared > 1)
        {
            ImGui::Separator();
            ImGui::TextWrapped(TR("%d pontos usam este objeto: as velocidades somam, como no mobile.",
                "%d points use this object: their speeds add up, as on mobile."), shared);
            if (ImGui::Button(TR("Copiar o giro para eles (mantem a direcao)", "Copy rotation to them (keeps direction)")))
            {
                const LightGroupRotateObject source = o;
                for (auto& g : groups)
                    for (auto& other : g->points)
                    {
                        LightGroupRotateObject& t = other->rotateObject;
                        if (!SameText(t.object, source.object)) continue;
                        const float fix = t.directionFix;
                        t = source;
                        t.directionFix = fix;
                    }
                TipMessage::Add(TR("Giro copiado", "Rotation copied"));
            }
        }

        ImGui::Spacing();
        if (Widgets::DangerButton(TR("Remover rotator deste ponto", "Remove this point's rotator"))) o.object.clear();
    }
}

void WindowRotateObject::Page(Vehicle* vehicle)
{
    if (!vehicle || !vehicle->HasLights() || !g_Editor.group)
    {
        ImGui::TextWrapped("%s", TR("Entre em um veiculo com giroflex para configurar os rotators.",
            "Get in a vehicle with lights to set up rotators."));
        return;
    }

    LightGroupList& groups = LightGroups::Get(vehicle->model);

    const ImVec2 button(ImGui::GetFontSize() * 9.0f, ImGui::GetFrameHeight() * 1.3f);
    if (Widgets::BigButton(TR("Giroflex", "Lights"), vehicle->AnyLightsOn(), IM_COL32(40, 120, 240, 255), button))
        vehicle->SetLights(!vehicle->AnyLightsOn(), true);
    ImGui::SameLine();
    Widgets::Toggle(TR("Mostrar direcao", "Show direction"), &g_Editor.showDirection);
    WindowEditingOptions::PointMarkersToggle();

    Widgets::Section(TR("Rotators desta viatura", "This vehicle's rotators"));
    RotatorList(groups);

    Widgets::Section(TR("Configurar", "Set up"));
    if (groups.size() > 1 && ImGui::BeginCombo(TR("Grupo", "Group"), g_Editor.group->name.c_str()))
    {
        for (int i = 0; i < (int)groups.size(); i++)
        {
            ImGui::PushID(i);
            if (ImGui::Selectable(groups[i]->name.c_str(), groups[i].get() == g_Editor.group))
            {
                g_Editor.group = groups[i].get();
                g_Editor.point = 0;
            }
            ImGui::PopID();
        }
        ImGui::EndCombo();
    }

    LightGroup& g = *g_Editor.group;
    if (g.points.empty())
    {
        ImGui::TextWrapped("%s", TR("Este grupo nao tem pontos de luz.", "This group has no light points."));
        return;
    }
    g_Editor.point = Clamp(g_Editor.point, 0, (int)g.points.size() - 1);

    ImGui::TextDisabled("%s", TR("Ponto de luz (* = tem rotator)", "Light point (* = has rotator)"));
    const float side = ImGui::GetFrameHeight() * 1.25f;
    const int perRow = std::max(1, (int)(ImGui::GetContentRegionAvail().x / (side + ImGui::GetStyle().ItemSpacing.x)));
    for (int i = 0; i < (int)g.points.size(); i++)
    {
        if (i % perRow) ImGui::SameLine();
        ImGui::PushID(1000 + i);
        const std::string& object = g.points[i]->rotateObject.object;
        const std::string label = std::to_string(i + 1) + (object.empty() || object == "[none]" ? "" : "*");
        if (Widgets::BigButton(label.c_str(), i == g_Editor.point, ImGui::GetColorU32(ImGuiCol_CheckMark), ImVec2(side, side)))
            g_Editor.point = i;
        ImGui::PopID();
    }

    ImGui::PushID(g_Editor.point);
    RotatorSettings(vehicle, groups, *g.points[g_Editor.point]);
    ImGui::PopID();

    Widgets::Section(TR("Giro do grupo (coronas andam em circulo)", "Group rotation (coronas move in a circle)"));
    Widgets::Toggle(TR("Girar o grupo", "Rotate group"), &g.rotate);
    if (g.rotate)
    {
        ImGui::SliderFloat(TR("Raio do giro", "Rotation radius"), &g.rotateDistance, 0.0f, 3.0f, "%.2f");
        ImGui::SliderFloat(TR("Velocidade do giro", "Rotation speed"), &g.rotateSpeed, 0.0f, 50.0f, "%.1f");
        Widgets::Toggle(TR("Girar ao contrario", "Reverse rotation"), &g.rotateInverse);
    }
}

