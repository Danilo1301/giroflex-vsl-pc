#pragma once

#include "pch.h"

class Vehicle;
class LightGroup;
class Point;
class Pattern;

class WindowController {
public:
    static bool HornHeld(int horn);
    static void Reposition();
    static bool Visible();
    static void Toggle();           // abre/fecha com o mouse
    static void Draw();
    static void Page();             // ajustes e teclas do controlador
    static bool IsOpen();           // aberto pela tecla
};
