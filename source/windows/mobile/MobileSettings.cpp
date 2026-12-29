#include "pch.h"
#include "MobileUI.h"
#include "windows/UICommon.h"

#include "Vehicles.h"
#include "EditorState.h"
#include "menu/Menu.h"

// "Opcoes" e "Painel superior (luzes)" do mobile, ligados aos ajustes equivalentes do PC
namespace Mobile {

namespace {
    void GlobalScreen(const std::string& title, const std::string& enable, const std::string& intensity, GlobalOptim* g)
    {
        Screen s;
        s.title = title;
        s.build = [enable, intensity, g](Rows& r) {
            r.Check(enable, &g->enabled);
            r.Options(TRS("Modo", "Mode"), g->mode, { TRS("Automatico", "Automatic"), "Manual" },
                [g](int v) { g->mode = v; });
            r.Int(TRS("Pontas - modo manual (0 = todos)", "Ends - manual mode (0 = all)"), &g->edgePair, 0, 50, 1, {}, false);
            r.Float(intensity, &g->intensity, 0.01f, 5.0f, 0.01f);
        };
        Push(s);
    }

    void OpenController()
    {
        Screen s;
        s.title = TRS("Configurar controlador", "Controller setup");
        s.build = [](Rows& r) {
            Settings& c = g_Settings;
            r.Check(TRS("Controlador na tela", "On-screen controller"), &c.controllerEnabled);
            r.Check(TRS("Mostrar ao entrar na viatura", "Show when entering"), &c.controllerOnEnter);
            r.Float(TRS("Tamanho", "Size"), &c.controllerScale, 0.3f, 2.0f, 0.05f);
            r.Check(TRS("Controle de mao (radio)", "Handset"), &c.controllerHandset);
            r.Check(TRS("Botoes ativos piscam", "Active buttons strobe"), &c.controllerStrobe);
            r.Int(TRS("Velocidade do pisca (ms)", "Strobe speed (ms)"), &c.controllerStrobeMs, 10, 100, 1);
            r.Check(TRS("OFF desliga todas as luzes", "OFF turns everything off"), &c.offTurnsOffAll);
            r.Float(TRS("Controlar a pe ate (m)", "On-foot range (m)"), &c.nearVehicleDist, 0.0f, 30.0f, 1.0f, {}, 1.0f);
            r.Check(TRS("Botao de abordagem", "Pull over button"), &c.pullFlash);
            r.Int(TRS("Abordagem - vezes", "Pull over - times"), &c.pullTimes, 1, 3, 1, {}, false);
            r.Int(TRS("Tempo aceso (ms)", "On time (ms)"), &c.pullOnMs, 100, 1000, 10);
            r.Int(TRS("Tempo apagado (ms)", "Off time (ms)"), &c.pullOffMs, 50, 1000, 10);
        };
        Push(s);
    }

    void OpenPanelPosition()
    {
        Screen s;
        s.title = TRS("Editar posicao", "Edit position");
        s.side = true;
        s.width = 240.0f;
        s.build = [](Rows& r) {
            const ImVec2 display = ImGui::GetIO().DisplaySize;
            // sem posicao salva o controlador fica no canto de baixo
            const float x = g_Settings.controllerX < 0 ? std::floor(display.x * 0.6f) : g_Settings.controllerX;
            const float y = g_Settings.controllerX < 0 ? std::floor(display.y * 0.55f) : g_Settings.controllerY;
            auto move = [](float nx, float ny) {
                g_Settings.controllerX = nx;
                g_Settings.controllerY = ny;
                WindowController::Reposition();
            };
            r.Float("X", x, 0.0f, display.x - 80.0f, 4.0f, [move, y](float v) { move(v, y); }, 1.0f);
            r.Float("Y", y, 0.0f, display.y - 60.0f, 4.0f, [move, x](float v) { move(x, v); }, 1.0f);
            if (!WindowController::Visible())
                r.Button(TRS("Mostrar o controlador", "Show the controller"), []() { WindowController::Toggle(); });
        };
        Push(s);
    }
}

Screen SettingsScreen()
{
    Screen s;
    s.title = TRS("Opcoes", "Options");
    s.build = [](Rows& r) {
        Settings& c = g_Settings;
        r.Button(TRS("Configurar controlador", "Controller setup"), []() { OpenController(); });
        r.Int(TRS("Estilo", "Style"), &c.mobileStyle, 0, 1, 1, {}, false);
        r.Button("Shadows", []() {
            GlobalScreen("Shadows", TRS("Shadows global (todas as viaturas)", "Global shadows (all vehicles)"),
                TRS("Intensidade global", "Global intensity"), &g_Settings.globalShadow);
        });
        r.Button(TRS("Reflexo", "Reflection"), []() {
            GlobalScreen(TRS("Reflexo", "Reflection"), TRS("Reflexo global (todas as viaturas)", "Global reflection (all vehicles)"),
                TRS("Intensidade global do reflexo", "Global reflection intensity"), &g_Settings.globalReflection);
        });
        r.Check("ShowDebug", &g_Editor.debug);
        r.Int(TRS("Tempo trocar padroes", "Pattern switch time"), &c.timeBetweenPatterns, 100, 100000, 10);
        r.Check(TRS("Ligar luzes com a sirene", "Siren turns on lights"), &c.lightsWithSiren);
        r.Check(TRS("Sirene funcional", "Working siren (NPCs give way)"), &c.npcYield);

        static const int intervals[] = { 0, 250, 500, 750, 1000, 2000 };
        std::vector<std::string> names;
        int current = 1;
        for (int i = 0; i < 6; i++)
        {
            names.push_back(std::to_string(intervals[i]));
            if (c.npcYieldIntervalMs == intervals[i]) current = i;
        }
        r.Options(TRS("Intervalo da sirene funcional (ms)", "Working siren interval (ms)"), current, names,
            [](int v) { g_Settings.npcYieldIntervalMs = intervals[v]; });
        r.Options(TRS("Reducao da sirene (1a pessoa)", "Siren reduction (1st person)"), c.sirenReduceMode,
            { "OFF", "ON", "ON 2" }, [](int v) { g_Settings.sirenReduceMode = v; });
        r.Int(TRS("Volume da sirene reduzida (1a pessoa)", "Reduced siren volume"), &c.sirenReduceVolume, 10, 200, 10, {}, false);
        r.Check(TRS("Otimizar reflexo", "Optimize reflection"), &c.optimizeReflection);
        r.Int(TRS("Reflexos por direcao", "Reflections per direction"), &c.optimizeReflectionMax, 1, 4, 1, {}, false);
        r.Check(TRS("Otimizacao pesada", "Heavy optimization"), &c.optimizeReflectionHeavy);
        r.Int(TRS("Qtd slots no painel", "Panel slot amount"), &c.panelSlots, 1, 20, 1, {}, false);
    };
    return s;
}

Screen PanelScreen()
{
    Screen s;
    s.title = "Giroflex VSL v3.9.7 (by Danilo1301)";
    s.build = [](Rows& r) {
        Settings& c = g_Settings;
        r.Check(TRS("Painel superior (luzes)", "Top panel (lights)"), &c.controllerEnabled);

        std::vector<std::string> radios = { "OFF" };
        for (int i = 0; i < (int)AudioLibrary::radios.size(); i++) radios.push_back(std::to_string(i));
        r.Options("Radio", PoliceRadio::playing ? PoliceRadio::index + 1 : 0, radios, [](int v) {
            PoliceRadio::Stop();
            if (v > 0) { PoliceRadio::index = v - 1; PoliceRadio::Toggle(); }
        });
        r.Float(TRS("Volume radio", "Radio volume"), &c.volumeRadio, 0.0f, 5.0f, 0.05f, {}, 1.0f, 2);
        r.Float(TRS("Volume sirene", "Siren volume"), &c.volumeSirens, 0.0f, 3.0f, 0.05f, {}, 1.0f, 2);
        r.Int(TRS("Distancia sirene", "Siren distance"), &c.sirenMaxDistance, 100, 800, 10);
        r.Check(TRS("Eco da sirene", "Siren echo"), &c.echo);
        r.Float(TRS("Intensidade do eco", "Echo intensity"), &c.echoWet, 0.0f, 100.0f, 1.0f, {}, 1.0f);
        r.Float(TRS("Feedback do eco", "Echo feedback"), &c.echoFeedback, 0.0f, 100.0f, 1.0f, {}, 1.0f);
        r.Float(TRS("Delay do eco (ms)", "Echo delay (ms)"), &c.echoDelayMs, 20.0f, 500.0f, 5.0f, {}, 1.0f);
        r.Check(TRS("Sempre ativo", "Always active"), &c.controllerOnEnter);
        r.Check(TRS("Mostrar botao das luzes", "Show lights button"), &c.panelLightsButton);
        r.Check(TRS("Desligar sirene ao sair", "Turn siren off on exit"), &c.turnOffSirenOnExit);
        r.Int(TRS("Giroflex viatura", "NPC patrol lights (%)"), &c.npcAutoChance, 0, 100, 20);
        r.Options(TRS("Troca de padroes", "Pattern switching"), c.patternAutoSwitch ? 1 : 0, { "Manual", "Auto" },
            [](int v) { g_Settings.patternAutoSwitch = v == 1; });
        r.Button(TRS("Editar posicao", "Edit position"), []() { OpenPanelPosition(); });
        const Action custom = []() { g_Settings.panelCustomColors = true; };
        const std::pair<std::string, CRGBA*> colors[] = { { TRS("Cor", "Color"), &c.panelColor },
            { TRS("Cor (active)", "Color (active)"), &c.panelActive }, { TRS("Cor (outline)", "Color (outline)"), &c.panelOutline } };
        for (const auto& item : colors)
        {
            const std::string name = item.first;
            CRGBA* color = item.second;
            r.Button(name, [name, color, custom]() {
                ColorScreen(name, nullptr, [color]() { return color; }, &g_Settings.presetsLed, false, custom);
            }).Dot(*color);
        }
        r.Float(TRS("Tamanho", "Size"), &c.controllerScale, 0.3f, 2.0f, 0.05f);
        r.Button(TRS("Fechar", "Close"), kRed, []() { Pop(); });
    };
    return s;
}

}
