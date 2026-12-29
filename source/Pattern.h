#pragma once

#include "Fields.h"

// Cor por LED dentro de um passo (patterns multicores)
struct LedColor {
    CRGBA corona = CRGBA(0, 0, 255, 255);
    CRGBA led = CRGBA(255, 255, 255, 255);
    CRGBA white = CRGBA(0, 0, 0, 0);   // alpha 0 = cor padrao do grupo
};

struct PatternStep {
    std::vector<int> data;
    int duration = 100;
    bool useCustomColor = false;
    CRGBA customColor = CRGBA(0, 0, 255, 255);
    bool useCustomLedColor = false;
    CRGBA customLedColor = CRGBA(255, 255, 255, 255);
    bool useCustomWhiteColor = false;
    CRGBA customWhiteColor = CRGBA(0, 0, 0, 0);
    std::vector<LedColor> ledColors;

    bool IsOn(int i) const { return i >= 0 && i < (int)data.size() && data[i] == 1; }
};

class Pattern {
public:
    std::string name;
    std::vector<PatternStep> steps;

    int Size() const { return steps.empty() ? 0 : (int)steps[0].data.size(); }
    bool HasColors() const;
    bool FromJSON(const Json::Value& value);
};
