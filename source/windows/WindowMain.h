#pragma once

#include "pch.h"

class Vehicle;
class LightGroup;
class Point;
class Pattern;

class WindowMain {
public:
    static void SetPage(int page);
    static void OpenRotators();
    static void Draw();
    static void PageHelp();
    static void OnConfigReload();   // descarta referencias a grupos antigos
    static void PageVehicle(Vehicle* vehicle);
};
