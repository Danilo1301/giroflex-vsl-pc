#pragma once

#include "Keybind.h"

class Keybinds {
public:
    static Keybind openMenu;
    static Keybind toggleLights;
    static Keybind openController;
    static Keybind reloadConfig;
    static Keybind toggleDebug;
    static Keybind siren;
    static Keybind horn;
    static Keybind horn2;
    static Keybind nextTone;
    static Keybind pattern1;
    static Keybind pattern2;
    static Keybind patternNext;
    static Keybind patternPrev;

    static void Reset();   // volta ao padrao (antes de ler o settings.json)

    template <class V> static void Fields(V& v)
    {
        v("keyMenu", openMenu.key); v("keyMenuMods", openMenu.mods);
        v("keyLights", toggleLights.key); v("keyLightsMods", toggleLights.mods);
        v("keyController", openController.key); v("keyControllerMods", openController.mods);
        v("keyReload", reloadConfig.key); v("keyReloadMods", reloadConfig.mods);
        v("keyDebug", toggleDebug.key); v("keyDebugMods", toggleDebug.mods);
        v("keySiren", siren.key); v("keySirenMods", siren.mods);
        v("keyHorn", horn.key); v("keyHornMods", horn.mods);
        v("keyHorn2", horn2.key); v("keyHorn2Mods", horn2.mods);
        v("keyNextTone", nextTone.key); v("keyNextToneMods", nextTone.mods);
        v("keyPattern1", pattern1.key); v("keyPattern1Mods", pattern1.mods);
        v("keyPattern2", pattern2.key); v("keyPattern2Mods", pattern2.mods);
        v("keyPatternNext", patternNext.key); v("keyPatternNextMods", patternNext.mods);
        v("keyPatternPrev", patternPrev.key); v("keyPatternPrevMods", patternPrev.mods);
    }
};
