#pragma once

#include <string>

struct PatternCycleStep {
    std::string pattern;      // nome do arquivo do pattern
    int duration = 0;         // ms; 0 = usa "tempo para trocar padroes"
    bool lerpColor = false;   // mantido por compatibilidade com o JSON da v2.x
};
