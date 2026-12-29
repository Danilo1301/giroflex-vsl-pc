#pragma once

// Teclado (codigos virtuais do Windows). Mods: 1 = Ctrl, 2 = Shift, 4 = Alt
class Input {
public:
    static void Update(bool active);          // uma vez por quadro
    static bool Down(int key);                // segurando
    static bool Pressed(int key);             // apertou agora
    static bool Hotkey(int key, int mods);    // apertou agora com os modificadores exatos
    static bool Held(int key, int mods);
    static int Mods();
    static int CaptureKey();                  // para configurar atalhos; 0 = nenhum
    static std::string Name(int key, int mods);

private:
    static bool current[256];
    static bool previous[256];
};
