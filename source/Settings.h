#pragma once

#include "Fields.h"
#include "Keybinds.h"

// Ajuste global de sombras/reflexo (vale para todas as viaturas)
struct GlobalOptim {
    bool enabled = false;
    int mode = 0;          // 0 = automatico, 1 = manual
    int edgePair = 1;      // manual: 0 = todos, 1 = pontas, 2 = 2o e penultimo...
    float intensity = 1.0f;
};

struct Settings {
    std::string language = "pt-br";

    // comportamento
    bool lightsWithSiren = true;
    bool defaultPatternsEnabled = true;
    int timeBetweenPatterns = 7000;
    int npcAutoChance = 0;          // 0..100 (NPC nasce com o giroflex ligado)
    bool npcYield = false;          // NPCs dao passagem
    int npcYieldIntervalMs = 250;
    float sideRange = 73.0f;        // alcance das luzes LADOS (graus), data/settings.ini: side_lights_visible_range
    bool patternAutoSwitch = false;   // troca automatica de patterns (desligada por padrao)
    bool disableOriginalLights = true;
    bool originalLightsOnlyModded = false;   // tirar so de quem tem giroflex configurado
    int lightIdOffset = 20;

    // desempenho
    int shadowMaxDistance = 60;
    int pointLightMaxDistance = 80;
    int shadowMaxPerVehicle = 0;    // 0 = sem limite
    int shadowMaxTotal = 0;
    bool optimizeReflection = false;
    int optimizeReflectionMax = 1;
    bool optimizeReflectionHeavy = false;
    GlobalOptim globalShadow;
    GlobalOptim globalReflection;

    // audio
    bool audioEnabled = true;
    float volumeSirens = 1.0f;
    float volumeHorn = 1.0f;
    float volumeRadio = 1.0f;
    int sirenMaxDistance = 100;
    bool fixLoudSounds = true;
    bool echo = false;
    float echoWet = 35.0f;
    float echoFeedback = 25.0f;
    float echoDelayMs = 120.0f;
    int sirenReduceMode = 0;        // 0 desligado, 1 no veiculo, 2 tambem a pe (1a pessoa)
    int sirenReduceVolume = 100;    // 100 = metade, 200 = normal
    bool turnOffSirenOnExit = false;
    bool npcToneChange = true;
    bool replaceGameSiren = true;  // viatura com audio proprio: nao toca a sirene original
    bool replaceGameHorn = true;   // com a sirene ligada, a buzina do jogo toca so o horn proprio

    // controlador (painel com mouse)
    bool controllerEnabled = true;
    bool controllerOnEnter = false;
    float controllerX = -1.0f;
    float controllerY = -1.0f;
    float controllerScale = 1.0f;
    bool handsetTools = true;        // botoes cadeado, PC, + e - a mostra no controle de mao
    bool handsetLocked = false;      // controle de mao fixado: nao arrasta
    bool controllerHandset = false;  // controlador em formato de radio de mao (igual ao mobile)
    bool offTurnsOffAll = true;
    bool controllerStrobe = false;   // botoes ativos piscam
    int controllerStrobeMs = 60;
    bool pullFlash = true;          // "Abordagem": pisca o giroflex
    int pullOnMs = 190;
    int pullOffMs = 180;
    int pullTimes = 3;
    float nearVehicleDist = 6.0f;   // controlar a viatura a pe

    // menu
    float uiScale = 1.0f;
    int theme = 0;
    bool lockPlayer = true;
    float mouseSpeed = 1.0f;
    float menuX = 0.0f, menuY = 0.0f;       // onde o menu foi deixado
    float menuW = 0.0f, menuH = 0.0f;       // 0 = ainda nao salvo
    int menuLayout = 0;                     // versao do desenho do menu
    bool showPoints = true;                 // bolinhas numeradas nos pontos, durante a edicao
    bool mobileMenu = false;                // menu no formato do mobile (ou o menu do PC)
    int mobileStyle = 0;                    // 0 preto, 1 azul ("Estilo" do mobile)
    float mobileX = -1.0f, mobileY = -1.0f; // posicao do menu mobile
    bool mobilePanel = false;               // tecla do grupo abre o "Painel de luzes" do mobile
    float mobilePanelX = -1.0f, mobilePanelY = -1.0f;
    int panelSlots = 20;                    // botoes AUX no controlador
    bool panelLightsButton = true;          // botao P.E no controlador
    bool panelCustomColors = false;         // liga ao editar as cores do painel
    CRGBA panelColor = CRGBA(109, 167, 100, 255);
    CRGBA panelActive = CRGBA(255, 131, 131, 255);
    CRGBA panelOutline = CRGBA(46, 77, 51, 255);

    // visual
    float coronaPull = 0.7f;        // afasta a corona da lataria, na direcao da camera (m)
    float ledBrightness = 1.5f;     // brilho do LED 3D aceso (1 = cor exata)
    bool ledPure = true;            // LED aceso ignora a textura do modelo

    // modo edicao (cores e tamanhos de destaque)
    CRGBA editLed = CRGBA(0, 0, 255, 255);
    CRGBA editCorona = CRGBA(255, 255, 255, 255);
    CRGBA editWhite = CRGBA(255, 255, 255, 255);
    int editCoronaSize = 100;
    int editWhiteSize = 100;

    // cores salvas (clique direito grava a cor atual)
    std::vector<CRGBA> presetsLed = DefaultPresets();
    std::vector<CRGBA> presetsCorona = DefaultPresets();
    std::vector<CRGBA> presetsWhite = DefaultPresets();

    static std::vector<CRGBA> DefaultPresets()
    {
        return { CRGBA(255, 0, 0, 255), CRGBA(0, 0, 255, 255), CRGBA(255, 255, 255, 255), CRGBA(255, 200, 0, 255),
                 CRGBA(0, 220, 255, 255), CRGBA(0, 255, 0, 255), CRGBA(0, 0, 0, 255) };
    }

    template <class V> void Fields(V& v)
    {
#define F(x) v(#x, x)
        F(language); F(lightsWithSiren); F(defaultPatternsEnabled); F(timeBetweenPatterns); F(npcAutoChance);
        F(npcYield); F(npcYieldIntervalMs); F(patternAutoSwitch); F(disableOriginalLights); F(originalLightsOnlyModded);
        v("light_id_offset", lightIdOffset);
        F(shadowMaxDistance); F(pointLightMaxDistance); F(shadowMaxPerVehicle); F(shadowMaxTotal);
        F(optimizeReflection); F(optimizeReflectionMax); F(optimizeReflectionHeavy);
        v("globalShadow", globalShadow.enabled); v("globalShadowMode", globalShadow.mode);
        v("globalShadowEdgePair", globalShadow.edgePair); v("globalShadowIntensity", globalShadow.intensity);
        v("globalReflection", globalReflection.enabled); v("globalReflectionMode", globalReflection.mode);
        v("globalReflectionEdgePair", globalReflection.edgePair); v("globalReflectionIntensity", globalReflection.intensity);
        F(audioEnabled); F(volumeSirens); F(volumeHorn); F(volumeRadio); F(sirenMaxDistance); F(fixLoudSounds);
        F(echo); F(echoWet); F(echoFeedback); F(echoDelayMs); F(sirenReduceMode); F(sirenReduceVolume);
        F(turnOffSirenOnExit); F(npcToneChange); F(replaceGameSiren); F(replaceGameHorn);
        F(controllerEnabled); F(controllerOnEnter); F(controllerX); F(controllerY); F(controllerScale); F(controllerHandset); F(handsetTools); F(handsetLocked);
        F(offTurnsOffAll); F(controllerStrobe); F(controllerStrobeMs); F(pullFlash); F(pullOnMs); F(pullOffMs); F(pullTimes); F(nearVehicleDist);
        F(menuX); F(menuY); F(menuW); F(menuH); F(menuLayout); F(showPoints);
        F(mobileMenu); F(mobileStyle); F(mobileX); F(mobileY);
        F(mobilePanel); F(mobilePanelX); F(mobilePanelY);
        F(panelSlots); F(panelLightsButton); F(panelCustomColors); F(panelColor); F(panelActive); F(panelOutline);
        F(uiScale); F(theme); F(lockPlayer); F(mouseSpeed); F(coronaPull); F(ledBrightness); F(ledPure);
        F(editLed); F(editCorona); F(editWhite); F(editCoronaSize); F(editWhiteSize);
        F(presetsLed); F(presetsCorona); F(presetsWhite);
        Keybinds::Fields(v);
#undef F
    }
};

extern Settings g_Settings;
