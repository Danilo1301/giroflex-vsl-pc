#pragma once

#include "pch.h"

#include <filesystem>

// Cores de UMA luz (LED) dentro de UM passo do pattern.
// Mesmo formato do mobile / do giroflex-pattern-editor:
//   { "coronaColor": {...}, "ledColor": {...}, "whiteCoronaColor": {...} }
struct PatternLedColor {
	CRGBA coronaColor = CRGBA(0, 0, 255, 255);
	CRGBA ledColor = CRGBA(255, 255, 255, 255);
	CRGBA whiteCoronaColor = CRGBA(0, 0, 0, 0); // a == 0 -> nao sobrescreve (usa a cor do ponto/grupo)
};

struct PatternStep {
	std::vector<int> values;
	int duration;

	// Multicor: quando true, cada luz usa ledColors[i] (corona, led e ponto branco).
	// Quando false (patterns antigos do PC) as cores vem do grupo / do ponto.
	bool useCustomLedColor = false;
	std::vector<PatternLedColor> ledColors;

	// Formato antigo do mobile (uma cor global por step). Na leitura isso e convertido
	// para ledColors, entao so serve para nao perder o dado.
	bool useCustomColor = false;
	CRGBA customColor = CRGBA(255, 255, 255, 255);
	bool useCustomWhiteCoronaColor = false;
	CRGBA customWhiteCoronaColor = CRGBA(0, 0, 0, 0);

	bool HasColorForLight(int index) const {
		return useCustomLedColor && index >= 0 && index < (int)ledColors.size();
	}
};

class Pattern {
public:
	std::vector<PatternStep*> steps;
	std::string name;
	std::string fileName;
	std::filesystem::directory_entry directoryEntry;

	Pattern(std::string name);

	PatternStep* AddStep(std::vector<int> values, int duration);
	//void RemoveStep(PatternStep* step);

	int GetMaxTime();

	// true se algum step usa cores individuais (pattern multicor)
	bool HasCustomColors() const;

	Json::Value ToJSON();
	void FromJSON(Json::Value value);
};
