#pragma once

#include "Fields.h"

enum class eRotateObjectAxis { X, Y, Z };
enum class eRotateMode { CONTINUOUS, OSCILLATE };

// Objeto do modelo que gira (rotator)
struct LightGroupRotateObject {
    bool rotate = true;
    bool rotateAlways = false;
    float speed = 5.0f;
    eRotateObjectAxis axis = eRotateObjectAxis::Z;
    std::string object = "";
    float directionFix = 0.0f;
    eRotateMode mode = eRotateMode::CONTINUOUS;
    float oscillationAngle = 90.0f;

    bool Active() const { return rotate && !object.empty() && object != "[none]"; }

    template <class V> void Fields(V& v)
    {
        v("rotate", rotate); v("rotateAlways", rotateAlways); v("speed", speed);
        v.Enum("axis", axis, 2); v("object", object); v("directionFix", directionFix);
        v.Enum("mode", mode, 1); v("oscillationAngle", oscillationAngle);
    }
};
