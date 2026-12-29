#pragma once

#include "pch.h"
#include "imgui.h"

class Vehicle;
class LightGroup;
class Point;
class Pattern;

class WindowHandset {
public:
    static ImVec2 Size();
    static bool Draw(Vehicle& vehicle, bool canClose, bool (&horn)[2]);
};
