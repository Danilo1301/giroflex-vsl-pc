#include "pch.h"
#include "Input.h"

bool Input::current[256] = {};
bool Input::previous[256] = {};

void Input::Update(bool active)
{
    for (int i = 0; i < 256; i++)
    {
        previous[i] = current[i];
        current[i] = active && (GetAsyncKeyState(i) & 0x8000) != 0;
    }
}

bool Input::Down(int key) { return key > 0 && key < 256 && current[key]; }
bool Input::Pressed(int key) { return key > 0 && key < 256 && current[key] && !previous[key]; }

int Input::Mods()
{
    return (current[VK_CONTROL] ? 1 : 0) | (current[VK_SHIFT] ? 2 : 0) | (current[VK_MENU] ? 4 : 0);
}

bool Input::Hotkey(int key, int mods) { return Pressed(key) && Mods() == mods; }
bool Input::Held(int key, int mods) { return Down(key) && (Mods() & mods) == mods; }

int Input::CaptureKey()
{
    for (int key = 8; key < 255; key++)
    {
        if (key == VK_CONTROL || key == VK_SHIFT || key == VK_MENU
            || (key >= VK_LSHIFT && key <= VK_RMENU) || key == VK_LWIN || key == VK_RWIN) continue;
        if (Pressed(key)) return key;
    }
    return 0;
}

std::string Input::Name(int key, int mods)
{
    if (key <= 0) return "-";
    std::string out;
    if (mods & 1) out += "Ctrl + ";
    if (mods & 4) out += "Alt + ";
    if (mods & 2) out += "Shift + ";
    if (key == VK_OEM_PLUS) return out + "+";
    if (key == VK_OEM_MINUS) return out + "-";

    char name[64] = {};
    const UINT scan = MapVirtualKeyA((UINT)key, MAPVK_VK_TO_VSC);
    LONG param = (LONG)(scan << 16);
    if (key >= VK_PRIOR && key <= VK_DELETE) param |= 1 << 24;   // teclas estendidas
    if (scan && GetKeyNameTextA(param, name, sizeof(name)) > 0) out += name;
    else out += "VK " + std::to_string(key);
    return out;
}
