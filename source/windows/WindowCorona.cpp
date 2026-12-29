#include "pch.h"
#include "windows/UICommon.h"
#include "Textures.h"

namespace {
    constexpr int GAME_CORONAS = 10;
}

void WindowCorona::Colors(LightGroup& g)
{
    Widgets::Section(TR("Cores das coronas", "Corona colors"));
    Widgets::Color(TR("Cor 1 (esquerda)", "Color 1 (left)"), g.color1, g_Settings.presetsCorona, true);
    Widgets::Color(TR("Cor 2 (direita)", "Color 2 (right)"), g.color2, g_Settings.presetsCorona, true);
    Widgets::Color(TR("Cor 3 (meio)", "Color 3 (middle)"), g.color3, g_Settings.presetsCorona, true);
    ImGui::TextWrapped("%s", TR("Patterns multicores usam as cores do proprio pattern.",
        "Multicolor patterns use their own colors."));

    Widgets::Section(TR("Ponto branco central", "Small center corona"));
    Widgets::Color(TR("Cor do ponto", "Center color"), g.smallWhiteCoronaColor, g_Settings.presetsWhite, true);
    ImGui::SliderFloat(TR("Tamanho (x corona)", "Size (x corona)"), &g.smallWhiteCoronaScale, 0.0f, 3.0f, "%.2f");
    const auto textures = WindowCorona::TextureNames();
    int texture = WindowCorona::TextureToIndex(g.smallWhiteCoronaTexture, g.smallWhiteCoronaTextureName);
    if (Widgets::Choice(TR("Textura##white", "Texture##white"), &texture, textures))
        WindowCorona::SetTexture(texture, g.smallWhiteCoronaTexture, g.smallWhiteCoronaTextureName);
}

void WindowCorona::Corona(LightGroup& g)
{
    ImGui::SliderFloat(TR("Tamanho", "Size"), &g.radius, 0.0f, 3.0f, "%.3f");
    const auto textures = WindowCorona::TextureNames();
    int texture = WindowCorona::TextureToIndex(g.coronaTexture, g.coronaTextureName);
    if (Widgets::Choice(TR("Textura", "Texture"), &texture, textures)) WindowCorona::SetTexture(texture, g.coronaTexture, g.coronaTextureName);
    ImGui::SliderFloat(TR("Afastar da lataria (extra)", "Pull from bodywork (extra)"), &g.nearClip, 0.0f, 2.0f, "%.2f");

    Widgets::Section("Flare");
    ImGui::SliderFloat(TR("Intensidade##flare", "Intensity##flare"), &g.flareIntensity, 0.0f, 3.0f, "%.2f");
    ImGui::SliderFloat(TR("Distancia##flare", "Distance##flare"), &g.flareDistance, 10.0f, 1000.0f, "%.0f");
    int flare = Clamp(g.flareTexture, 1, 2) - 1;
    if (Widgets::Choice(TR("Tipo de flare", "Flare type"), &flare, { "Sun", "Headlights" })) g.flareTexture = flare + 1;

    Widgets::Section(TR("Efeitos", "Effects"));
    Widgets::Toggle(TR("Fade alternado (metades)", "Alternating fade (halves)"), &g.fade);
    ImGui::SliderInt(TR("Velocidade do fade (ms)", "Fade speed (ms)"), &g.fadeSpeed, 50, 2000);
    Widgets::Toggle(TR("Fade suave nos LEDs", "Smooth LED fade"), &g.smoothLedFade);
    ImGui::SliderInt(TR("Tempo do fade suave (ms)", "Smooth fade time (ms)"), &g.smoothLedFadeSpeed, 10, 1000);
    if (ImGui::Button(TR("Giro do grupo e rotators...", "Group rotation and rotators..."))) WindowMain::OpenRotators();
}

std::vector<std::string> WindowCorona::TextureNames()
{
    std::vector<std::string> out;
    for (int id = 0; id < GAME_CORONAS; id++) out.push_back(Textures::CoronaLabel(id));
    for (const auto& name : Textures::ExtraNames()) out.push_back("extra: " + name);
    return out;
}

int WindowCorona::TextureToIndex(int id, const std::string& extra)
{
    const auto extras = Textures::ExtraNames();
    for (int i = 0; i < (int)extras.size(); i++)
        if (extras[i] == extra) return GAME_CORONAS + i;
    return Clamp(id, 0, GAME_CORONAS - 1);
}

void WindowCorona::SetTexture(int index, int& id, std::string& extra)
{
    const auto extras = Textures::ExtraNames();
    if (index >= GAME_CORONAS && index - GAME_CORONAS < (int)extras.size())
        extra = extras[index - GAME_CORONAS];
    else
    {
        id = Clamp(index, 0, GAME_CORONAS - 1);
        extra.clear();
    }
}
