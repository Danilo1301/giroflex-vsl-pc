#pragma once

#include "pch.h"

class Vehicle;
class LightGroup;
class Point;
class Pattern;

class WindowCorona {
public:
    static void Colors(LightGroup& g);
    static void Corona(LightGroup& g);    // corona, flare e efeitos
    // lista: as coronas do jogo (eCoronaType) e depois as de data/lights/extras
    static std::vector<std::string> TextureNames();
    static int TextureToIndex(int id, const std::string& extra);
    static void SetTexture(int index, int& id, std::string& extra);
};
