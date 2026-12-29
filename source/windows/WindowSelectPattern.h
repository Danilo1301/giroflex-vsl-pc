#pragma once

#include "pch.h"

class Vehicle;
class LightGroup;
class Point;
class Pattern;

class WindowSelectPattern {
public:
    static void Preview(const Pattern& pattern, const LightGroup* group, float height);
    static void Group(Vehicle* vehicle, LightGroup& g);   // patterns do grupo
    static void Page();                                   // todos os patterns
};
