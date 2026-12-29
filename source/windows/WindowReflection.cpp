#include "pch.h"
#include "windows/UICommon.h"

namespace {
    std::vector<std::string> ReflectionDirs(bool second)
    {
        std::vector<std::string> out;
        if (second) out.push_back("OFF");
        out.push_back(TR("Padrao (segue a luz)", "Default (follows light)"));
        out.push_back(TR("Frente", "Front"));
        out.push_back(TR("Tras", "Back"));
        out.push_back(TR("Lados", "Sides"));
        out.push_back(TR("Frente + Lados", "Front + Sides"));
        out.push_back(TR("Tras + Lados", "Back + Sides"));
        return out;
    }
}

void WindowReflection::Section(LightGroup& g)
{
    Widgets::Section(TR("Luz dinamica simples", "Simple dynamic light"));
    ImGui::SliderFloat(TR("Intensidade##point", "Intensity##point"), &g.pointLightIntensity, 0.0f, 3.0f, "%.2f");
    ImGui::SliderFloat(TR("Alcance##point", "Range##point"), &g.pointLightDistance, 1.0f, 100.0f, "%.0f");

    Widgets::Section(TR("Reflexo realista", "Realistic reflection"));
    ImGui::TextDisabled("%s", TR("O reflexo realista substitui a luz simples.", "Realistic reflection replaces the simple light."));
    ImGui::SliderFloat(TR("Intensidade##real", "Intensity##real"), &g.reflIntensity, 0.0f, 5.0f, "%.2f");
    ImGui::SliderFloat(TR("Alcance##real", "Range##real"), &g.reflDistance, 1.0f, 100.0f, "%.0f");
    ImGui::DragFloat3(TR("Deslocamento", "Offset"), &g.reflOffset.x, 0.01f, -10.0f, 10.0f);
    ImGui::SliderFloat(TR("Largura (leque)", "Width (fan)"), &g.reflScaleX, 0.1f, 5.0f, "%.2f");
    ImGui::SliderFloat(TR("Comprimento", "Length"), &g.reflScaleY, 0.1f, 5.0f, "%.2f");
    Widgets::Choice(TR("Direcao 1", "Direction 1"), &g.reflDir1, ReflectionDirs(false));
    Widgets::Choice(TR("Direcao 2", "Direction 2"), &g.reflDir2, ReflectionDirs(true));
    ImGui::SliderFloat(TR("Distancia minima (100 = 1 m)", "Minimum distance (100 = 1 m)"),
        &g.reflMinDistance, 0.5f, 600.0f, "%.0f");

    Widgets::Section(TR("Iluminar a propria viatura", "Light own vehicle"));
    Widgets::Toggle(TR("Ativar##own", "Enable##own"), &g.illuminateOwn);
    ImGui::SliderFloat(TR("Intensidade##own", "Intensity##own"), &g.illuminateOwnIntensity, 0.0f, 1.0f, "%.2f");
}

