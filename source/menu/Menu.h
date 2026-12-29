#pragma once

#include "pch.h"
#include "imgui.h"
#include "menu/TipMessage.h"

// Menu em Dear ImGui (DirectX 9) com mouse
class Menu {
public:
    static bool open;                // janela principal
    static bool controllerCursor;    // controlador com mouse liberado

    static void Init();
    static void Shutdown();
    static void Render();            // uma vez por quadro
    static void OnDeviceLost();
    static void OnDeviceReset();

    static void SetOpen(bool value);
    static void SetControllerCursor(bool value);
    static bool WantsTextInput();
    static void ApplyTheme();
    static void RequestFontReload() { reloadFonts = true; }
    static float Scale();

    static ImFont* bold;
    static ImFont* big;
    static ImFont* mobile;           // texto do menu no formato do mobile

private:
    static bool initialized;
    static bool captured;
    static bool reloadFonts;
    static void SetCapture(bool value);
    static void LoadFonts();
};
