#pragma once

#include "pch.h"

class Vehicle;
class LightGroup;
class Point;
class Pattern;

class WindowLightGroup {
public:
    static void General(Vehicle* vehicle, LightGroup& g);
    static bool More(Vehicle* vehicle, LightGroup& g);   // false = grupo excluido
    static void Cards(LightGroup& g);     // liga/desliga os efeitos do grupo
    static void Page(Vehicle* vehicle);
};
