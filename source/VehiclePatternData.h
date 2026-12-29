#pragma once

#include "pch.h"
#include "PatternLoop.h"

// Estado de um LED no quadro atual
struct LedFrame {
    CVector local;                  // posicao no espaco do veiculo
    CVector base;                   // posicao antes de acompanhar o dummy
    bool on = false;
    float intensity = 0.0f;         // fade / fade suave
    float viewMult = 1.0f;          // angulo de visao (FRENTE/TRAS/LADOS/rotator)
    CRGBA corona, led, ledOff, white;
};

// Estado de um grupo de luzes em um veiculo
struct GroupState {
    PatternLoop patternLoop;
    PatternLoop stepLoop;
    std::string pattern;            // pattern atual
    int stepNumber = 0;
    bool initialized = false;
    bool lightsOn = false;
    bool paused = false;            // painel do grupo

    float fadeA = 1.0f, fadeB = 0.0f;
    bool fadeDirection = false;
    float rotateAngle = 0.0f;
    std::vector<float> smooth;
    std::vector<LedFrame> leds;
};
