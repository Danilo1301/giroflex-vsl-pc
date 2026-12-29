#pragma once

#include "pch.h"

#include "Patterns.h"
#include "Point.h"
#include "Keybinds.h"

#include <filesystem>

// Configuracao dos LEDs 3D do grupo (igual ao mobile).
//
// O ponto N do grupo (N = 0, 1, 2...) procura o objeto:
//   lightbar-led-(N + startIndex)   se useLightbarLeds
//   led-(N + normalStartIndex)      se useNormalLeds
//
// Ex.: giroflex com a parte da FRENTE = lightbar-led-1 ao 9 e a de TRAS = lightbar-led-10 ao 20
//   grupo da frente: 9 pontos,  startIndex = 1
//   grupo de tras:   11 pontos, startIndex = 10
struct LightbarSettings {
	bool useLightbarLeds = false;
	std::string object_prefix = "lightbar-led-";
	int startIndex = 1;

	bool useNormalLeds = false;
	std::string normal_prefix = "led-";
	int normalStartIndex = 1;

	// Cor do LED aceso: 1 = lado esquerdo, 2 = lado direito, 3 = luz do meio (igual as cores 1/2/3 da corona)
	CRGBA ledOnColor = CRGBA(255, 255, 255);   // cor 1 (campo antigo, continua sendo salvo/lido)
	CRGBA ledOnColor2 = CRGBA(255, 255, 255);
	CRGBA ledOnColor3 = CRGBA(255, 255, 255);
	CRGBA ledOffColor = CRGBA(30, 0, 0);

	bool UsesLedObjects() const { return useLightbarLeds || useNormalLeds; }

	// O objeto "nameUpper" (nome do atomic em MAIUSCULAS) e o LED do ponto pointIndex?
	bool MatchesLedName(const std::string& nameUpper, int pointIndex) const {
		if (useLightbarLeds && nameUpper == ToUpper(object_prefix + std::to_string(pointIndex + startIndex))) return true;
		if (useNormalLeds && nameUpper == ToUpper(normal_prefix + std::to_string(pointIndex + normalStartIndex))) return true;
		return false;
	}
};

static double arch_fn_parabola(float x, float curve, float len)
{
	return -(pow(x, 2) * (double)curve) + (((double)len * (double)curve) * (double)x);
}

class LightGroup {
public:
	std::string fileName = "";
	int modelId;
	std::filesystem::directory_entry modelDirectoryEntry;

	LightbarSettings lightbarSettings;

	Keybind keybindMenu = Keybind("Z", KEYBIND_FLAGS::CTRL);

	std::string name = "Light group";

	bool isPositionLightGroup = false;

	CRGBA color1 = CRGBA(255, 0, 0);
	CRGBA color2 = CRGBA(0, 0, 255);
	CRGBA color3 = CRGBA(255, 255, 255);

	bool reflect = false;
	float reflectionIntensity = 0.5f;
	float reflectionDistance = 50.0f;
	bool turnOnSiren = true;
	float size = 0.2f;
	float distance = 0.3f;
	float curve = 0.0f;
	float nearClip = 0.3f;
	eCoronaFlareType flareType = eCoronaFlareType::FLARETYPE_NONE;
	float flareDistance = 150.0;
	float flareIntensity = 1.0f;
	eCoronaType type = eCoronaType::CORONATYPE_SHINYSTAR;
	eSirenDirection direction = eSirenDirection::BOTH;
	bool usePatternColors = false;
	CVector position = CVector(0, 0, 0);
	std::vector<Point*> points;
	bool pointsPositionFixed = false;
	std::vector<PatternCycleStep*> patternCycleSteps;
	int patternOffset = 0;
	bool useSmallWhiteCorona = true;
	CRGBA smallWhiteCoronaColor = CRGBA(255, 255, 255, 255); // cor padrao do ponto branco (cada ponto pode ter a sua)
	float smallWhiteCoronaScale = 0.4f;
	eCoronaType smallWhiteCoronaType = eCoronaType::CORONATYPE_SHINYSTAR;
	bool freezeLights = false;
	bool alwaysEnabled = false;

	LightGroup(int modelId);

	Point* AddPoint();
	Point* AddPoint(eSirenPosition sirenPosition);
	void RemovePoint(Point* point);
	void SetNumberOfPoints(int amount);

	void AddPatternCycleStep(Pattern* pattern, int duration);
	void RemovePatternCycleStep(PatternCycleStep* patternCycleStep);
	void RemoveAllPatternCycleSteps();

	void FindNewPatterns();

	void Destroy();

	void RemoveAllPoints();

	Json::Value ToJSON();
	void FromJSON(Json::Value value);
};