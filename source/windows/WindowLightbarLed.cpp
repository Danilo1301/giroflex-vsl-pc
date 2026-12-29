#include "pch.h"
#include "windows/UICommon.h"

void WindowLightbarLed::Section(Vehicle* vehicle, LightGroup& g)
{
    LightbarSettings& leds = g.leds;
    int found = 0;
    for (const std::string& name : vehicle->FrameNames())
        if (name.rfind("led-", 0) == 0 || name.rfind(Lower(leds.objectPrefix), 0) == 0) found++;
    ImGui::TextDisabled("%s: %d", TR("Pecas de LED encontradas no modelo", "LED parts found in the model"), found);

    Widgets::Toggle(TR("Usar pecas \"lightbar-led-\"", "Use \"lightbar-led-\" parts"), &leds.useLightbarLeds);
    Widgets::Toggle(TR("Usar pecas \"led-\"", "Use \"led-\" parts"), &leds.useNormalLeds);

    if (ImGui::TreeNode(TR("Nomes e numeracao das pecas", "Part names and numbering")))
    {
        ImGui::SliderInt(TR("Comeca em (lightbar)", "Starts at (lightbar)"), &leds.lightbarStartIndex, 0, 100);
        char prefix[48];
        std::snprintf(prefix, sizeof(prefix), "%s", leds.objectPrefix.c_str());
        if (ImGui::InputText(TR("Prefixo do objeto", "Object prefix"), prefix, sizeof(prefix))) leds.objectPrefix = prefix;
        ImGui::SliderInt(TR("Comeca em (led)", "Starts at (led)"), &leds.normalStartIndex, 0, 100);
        ImGui::TreePop();
    }

    Widgets::Section(TR("Cores dos LEDs", "LED colors"));
    Widgets::Color(TR("LED cor 1", "LED color 1"), leds.color1, g_Settings.presetsLed);
    Widgets::Color(TR("LED cor 2", "LED color 2"), leds.color2, g_Settings.presetsLed);
    Widgets::Color(TR("LED cor 3", "LED color 3"), leds.color3, g_Settings.presetsLed);
    Widgets::Color(TR("LED apagado", "LED off"), leds.colorOff, g_Settings.presetsLed);
}

