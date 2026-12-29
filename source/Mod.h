#pragma once

class Mod {
public:
    static const char* Version() { return "3.1.0"; }

    static void Init();             // depois que o RenderWare inicia
    static void Update();           // logica do jogo (cada quadro)
    static void Pause();            // menu do jogo / perda de foco
    static void Draw();             // menu
    static void Shutdown();

    static void RequestReload() { reloadRequested = true; }

private:
    static bool initialized;
    static bool reloadRequested;
    static void Reload();
    static void HandleKeys();
};
