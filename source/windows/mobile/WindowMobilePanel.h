#pragma once

#include "pch.h"

class Vehicle;
class LightGroup;
class Point;
class Pattern;

class WindowMobilePanel {
public:
    static bool Draw(Vehicle& vehicle);   // false = fechar
};
