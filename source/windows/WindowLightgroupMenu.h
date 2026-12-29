#pragma once

#include "pch.h"

class Vehicle;
class LightGroup;
class Point;
class Pattern;

class WindowLightgroupMenu {
public:
    static bool Visible();
    static void Toggle(LightGroup* group);   // nullptr fecha
    static void Draw();
};
