#include "pch.h"
#include "windows/UICommon.h"
#include "Keybinds.h"
#include "Mod.h"

namespace {
    void GlobalOptimEditor(const char* id, GlobalOptim& g)
    {
        ImGui::PushID(id);
        Widgets::Toggle(TR("Ativar", "Enable"), &g.enabled);
        if (g.enabled)
        {
            Widgets::Choice(TR("Modo", "Mode"), &g.mode, { TR("Automatico", "Automatic"), "Manual" });
            if (g.mode == 1)
                ImGui::SliderInt(TR("Par de pontas (0 = todos)", "End pair (0 = all)"), &g.edgePair, 0, 25);
            ImGui::SliderFloat(TR("Intensidade", "Intensity"), &g.intensity, 0.01f, 5.0f, "%.2f");
        }
        ImGui::PopID();
    }
}

void WindowSettings::Page()
{
    Settings& s = g_Settings;

    if (Widgets::Fold(TR("Giroflex", "Lights"), true))
    {
        Widgets::Toggle(TR("Sirene liga o giroflex", "Siren turns on lights"), &s.lightsWithSiren);
        Widgets::Toggle(TR("Grupos novos usam todos os patterns", "New groups use all patterns"), &s.defaultPatternsEnabled);
        ImGui::DragInt(TR("Tempo para trocar patterns (ms)", "Time between patterns (ms)"), &s.timeBetweenPatterns,
            100.0f, 100, 100000);
        WindowEditingOptions::AutoPatternToggle();
        WindowEditingOptions::PointMarkersToggle();
        Widgets::Toggle(TR("Tirar coronas e reflexos originais do giroflex", "Remove the original siren coronas and reflections"),
            &s.disableOriginalLights);
        if (s.disableOriginalLights)
            Widgets::Toggle(TR("So em veiculos com giroflex do mod", "Only on vehicles with mod lights"), &s.originalLightsOnlyModded);
        ImGui::SliderFloat(TR("Alcance das luzes LADOS (graus)", "SIDES lights range (degrees)"), &s.sideRange,
            10.0f, 89.0f, "%.0f");
    }

    if (Widgets::Fold(TR("Coronas e LEDs", "Coronas and LEDs")))
    {
        ImGui::SliderFloat(TR("Corona na frente da lataria (m)", "Corona in front of bodywork (m)"),
            &s.coronaPull, 0.0f, 2.0f, "%.2f");
        ImGui::SliderFloat(TR("Brilho dos LEDs 3D", "3D LED brightness"), &s.ledBrightness, 1.0f, 3.0f, "%.1f");
        Widgets::Toggle(TR("LED aceso com cor pura (sem textura)", "Lit LED in pure color (no texture)"), &s.ledPure);
    }

    if (Widgets::Fold(TR("Aparencia", "Appearance")))
    {
        if (ImGui::BeginCombo(TR("Idioma", "Language"), Localization::current.c_str()))
        {
            for (const auto& lang : Localization::available)
                if (ImGui::Selectable(lang.c_str(), lang == Localization::current))
                    Localization::current = s.language = lang;
            ImGui::EndCombo();
        }
        if (Widgets::Choice(TR("Cor do menu", "Menu color"), &s.theme,
            { TR("Azul", "Blue"), TR("Vermelho", "Red"), TR("Verde", "Green"), TR("Ambar", "Amber") }))
            Menu::ApplyTheme();
        static float uiScale = 0.0f;
        if (!ImGui::IsAnyItemActive()) uiScale = s.uiScale;
        ImGui::SliderFloat(TR("Tamanho do menu", "Menu size"), &uiScale, 0.6f, 2.0f, "%.2f");
        if (ImGui::IsItemDeactivatedAfterEdit()) { s.uiScale = uiScale; Menu::RequestFontReload(); }
        Widgets::Toggle(TR("Travar o personagem com o menu aberto", "Lock the player while the menu is open"), &s.lockPlayer);

        ImGui::SliderFloat(TR("Velocidade do mouse", "Mouse speed"), &s.mouseSpeed, 0.2f, 3.0f, "%.2f");
    }

    if (Widgets::Fold(TR("Teclas", "Keys")))
    {
        Widgets::KeyButton(TR("Abrir menu", "Open menu"), &Keybinds::openMenu.key, &Keybinds::openMenu.mods);
        Widgets::KeyButton(TR("Ligar/desligar giroflex", "Toggle lights"), &Keybinds::toggleLights.key, &Keybinds::toggleLights.mods);
        Widgets::KeyButton(TR("Recarregar arquivos", "Reload files"), &Keybinds::reloadConfig.key, &Keybinds::reloadConfig.mods);
        Widgets::KeyButton("Debug", &Keybinds::toggleDebug.key, &Keybinds::toggleDebug.mods);
        if (!Keybinds::openMenu.key) { Keybinds::openMenu.key = 'L'; Keybinds::openMenu.mods = 1; }   // o menu sempre precisa de uma tecla
    }

    if (Widgets::Fold("NPCs"))
    {
        int chance = s.npcAutoChance / 20;
        if (Widgets::Choice(TR("Chance de nascer com giroflex ligado", "Chance to spawn with lights on"), &chance,
            { "0%", "20%", "40%", "60%", "80%", "100%" }))
            s.npcAutoChance = chance * 20;
        Widgets::Toggle(TR("NPCs dao passagem", "NPCs give way"), &s.npcYield);
        static const int intervals[] = { 0, 250, 500, 750, 1000, 2000 };
        int interval = 1;
        for (int i = 0; i < 6; i++)
            if (s.npcYieldIntervalMs == intervals[i]) interval = i;
        if (Widgets::Choice(TR("Atualizar a cada", "Refresh every"), &interval,
            { TR("So ao ligar", "Only on start"), "250 ms", "500 ms", "750 ms", "1 s", "2 s" }))
            s.npcYieldIntervalMs = intervals[interval];
    }

    if (Widgets::Fold(TR("Desempenho", "Performance")))
    {
        ImGui::SliderInt(TR("Distancia das sombras", "Shadow distance"), &s.shadowMaxDistance, 10, 200);
        ImGui::SliderInt(TR("Distancia das luzes dinamicas", "Dynamic light distance"), &s.pointLightMaxDistance, 10, 200);
        ImGui::SliderInt(TR("Sombras por viatura (0 = sem limite)", "Shadows per vehicle (0 = no limit)"),
            &s.shadowMaxPerVehicle, 0, 48);
        ImGui::SliderInt(TR("Sombras no total (0 = sem limite)", "Total shadows (0 = no limit)"), &s.shadowMaxTotal, 0, 200);
        Widgets::Toggle(TR("Otimizar reflexo realista", "Optimize realistic reflection"), &s.optimizeReflection);
        if (s.optimizeReflection)
        {
            ImGui::SliderInt(TR("Grupos por direcao", "Groups per direction"), &s.optimizeReflectionMax, 1, 4);
            Widgets::Toggle(TR("Modo pesado (manter grupos ligados)", "Heavy mode (keep groups on)"),
                &s.optimizeReflectionHeavy);
        }
    }

    if (Widgets::Fold(TR("Sombra global", "Global shadow")))
    {
        GlobalOptimEditor("shadow", s.globalShadow);
    }

    if (Widgets::Fold(TR("Reflexo global", "Global reflection")))
    {
        GlobalOptimEditor("reflection", s.globalReflection);
    }

    if (Widgets::Fold(TR("Modo edicao", "Edit mode")))
    {
        Widgets::Color(TR("Cor dos LEDs", "LED color"), s.editLed, s.presetsLed);
        Widgets::Color(TR("Cor das coronas", "Corona color"), s.editCorona, s.presetsCorona);
        Widgets::Color(TR("Cor do ponto branco", "White point color"), s.editWhite, s.presetsWhite);
        ImGui::SliderInt(TR("Tamanho das coronas %", "Corona size %"), &s.editCoronaSize, 10, 300);
        ImGui::SliderInt(TR("Tamanho do branco %", "White size %"), &s.editWhiteSize, 10, 300);
    }

    if (Widgets::Fold(TR("Avancado", "Advanced")))
    {
        ImGui::DragInt("light_id_offset", &s.lightIdOffset, 1.0f, 0, 1000);
        if (ImGui::Button(TR("Recarregar todos os arquivos", "Reload all files"))) Mod::RequestReload();
        ImGui::SameLine();
        if (ImGui::Button(TR("Salvar tudo", "Save all")))
        {
            if (Config::Save()) TipMessage::Add(TR("Configuracoes salvas", "Settings saved"));
            else TipMessage::Add(Config::lastError, true);
        }
    }
}

