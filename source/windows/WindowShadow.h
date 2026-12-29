#pragma once

#include "pch.h"

class Vehicle;
class LightGroup;
class Point;
class Pattern;

class WindowShadow {
public:
    static void Group(LightGroup& g);
    static void PointSection(Point& p);
};
