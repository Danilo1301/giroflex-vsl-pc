#include "pch.h"
#include "windows/UICommon.h"
#include "Textures.h"

void WindowShadow::Group(LightGroup& g)
{
    GroundShadow& s = g.ground;
    ImGui::SliderFloat(TR("Intensidade", "Intensity"), &s.intensity, 0.0f, 2.0f, "%.2f");
    ImGui::SliderFloat(TR("Tamanho", "Size"), &s.size, 0.1f, 20.0f, "%.2f");
    ImGui::DragFloat(TR("Posicao X (lado)", "Position X (side)"), &s.positionX, 0.01f, -20.0f, 20.0f);
    ImGui::DragFloat(TR("Posicao Y (frente)", "Position Y (front)"), &s.positionY, 0.01f, -20.0f, 20.0f);
    ImGui::SliderFloat(TR("Rotacao", "Rotation"), &s.rotation, -PI_F, PI_F, "%.2f rad");
    ImGui::SliderInt(TR("Textura (extraShadows)", "Texture (extraShadows)"), &s.texture, 1, Textures::LastShadow());
    Widgets::Toggle(TR("Espelhar textura por lado", "Mirror texture per side"), &s.flip);
    ImGui::SliderInt(TR("So LEDs das pontas (0 = todos)", "End LEDs only (0 = all)"), &g.shadowEdgePair, 0, 25);
}

void WindowShadow::PointSection(Point& p)
{
    Widgets::Toggle(TR("Sombra no chao propria", "Own ground shadow"), &p.useCustomShadow);
    if (p.useCustomShadow)
    {
        GroundShadow& s = p.ground;
        Widgets::Toggle(TR("Desenhar", "Draw"), &s.render);
        ImGui::SliderFloat(TR("Intensidade##g", "Intensity##g"), &s.intensity, 0.0f, 2.0f, "%.2f");
        ImGui::SliderFloat(TR("Tamanho##g", "Size##g"), &s.size, 0.1f, 20.0f, "%.2f");
        ImGui::DragFloat("X##g", &s.positionX, 0.01f, -20.0f, 20.0f);
        ImGui::DragFloat("Y##g", &s.positionY, 0.01f, -20.0f, 20.0f);
        ImGui::SliderFloat(TR("Rotacao##g", "Rotation##g"), &s.rotation, -PI_F, PI_F);
        ImGui::SliderInt(TR("Textura##g", "Texture##g"), &s.texture, 1, Textures::LastShadow());
        Widgets::Toggle(TR("Espelhar##g", "Mirror##g"), &s.flip);
    }

    Widgets::Section(TR("Sombra por textura", "Textured shadow"));
    LightGroupShadow& s = p.shadow;
    Widgets::Toggle(TR("Ativar##txd", "Enable##txd"), &s.enabled);
    if (!s.enabled) return;
    ImGui::SliderInt(TR("Textura##txd", "Texture##txd"), &s.textureIndex, 1, Textures::LastShadow());
    ImGui::DragFloat2("X / Y##txd", &s.position.x, 0.01f, -20.0f, 20.0f);
    ImGui::SliderFloat(TR("Angulo", "Angle"), &s.angle, 0.0f, 360.0f, "%.0f deg");
    ImGui::DragFloat(TR("Largura", "Width"), &s.width, 0.02f, 0.0f, 30.0f);
    ImGui::DragFloat(TR("Altura", "Height"), &s.height, 0.02f, 0.0f, 30.0f);
    ImGui::SliderFloat(TR("Intensidade##txd", "Intensity##txd"), &s.intensity, 0.0f, 2.0f);
    Widgets::Toggle(TR("Sombra girando", "Rotating shadow"), &s.rotate);
    ImGui::DragFloat(TR("Raio do giro##txd", "Rotation radius##txd"), &s.rotateOffsetPos, 0.02f, -20.0f, 20.0f);
    ImGui::SliderFloat(TR("Fase do giro", "Rotation phase"), &s.rotateOffsetAngle, 0.0f, 360.0f, "%.0f deg");
}

