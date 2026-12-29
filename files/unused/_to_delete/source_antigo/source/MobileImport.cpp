#include "MobileImport.h"

#include "LightGroup.h"
#include "LightGroups.h"
#include "Patterns.h"
#include "CoronaTextures.h"

#include "log/Log.h"

#include <fstream>
#include <algorithm>

static const int MOBILE_PATTERN_TIME = 7000; // mobile: Patterns::m_TimeBetweenPatterns

bool MobileImport::IsMobileLightGroupJSON(const Json::Value& v)
{
	if (!v.isObject()) return false;

	// campos que so existem no PC
	if (v.isMember("patternCycleSteps") || v.isMember("position") || v.isMember("lightbarSettings")) return false;

	return v.isMember("offset") || v.isMember("radius") || v.isMember("useLightbarLEDs") ||
		v.isMember("useNormalLEDs") || (v.isMember("patterns") && v["patterns"].isObject());
}

static void ReadPoint(Point* point, Json::Value p, LightGroup* lg, int index, int total, const Json::Value& g)
{
	point->position = ValidateCVector(p["customOffset"], point->position);

	point->useCustomColor = ValidateValue(p["useCustomColor"], false).asBool();
	point->customColor = ValidateColor(p["customColor"], point->customColor);

	// Cor individual do LED. No mobile ela vale junto com a "cor individual" do ponto
	// (useCustomColor) -- o PC tem um flag proprio, entao ligamos se qualquer um estiver ligado.
	bool ledCustom = ValidateValue(p["useCustomLedColor"], false).asBool() || point->useCustomColor;
	if (!p["customLedColor_on"].empty() || !p["customLedColor_off"].empty())
	{
		point->useCustomEnabledColor = ledCustom;
		point->enabledColor = ValidateColor(p["customLedColor_on"], point->enabledColor);
		point->disabledColor = ValidateColor(p["customLedColor_off"], point->disabledColor);
	}

	// ponto branco individual
	point->useCustomWhiteCoronaColor = ValidateValue(p["useCustomWhiteCoronaColor"], false).asBool();
	point->customWhiteCoronaColor = ValidateColor(p["customWhiteCoronaColor"], point->customWhiteCoronaColor);
	point->whiteCoronaScale = ValidateValue(p["whiteCoronaScale"], point->whiteCoronaScale).asFloat();
	point->whiteCoronaCount = ValidateValue(p["whiteCoronaCount"], point->whiteCoronaCount).asInt();
	point->whiteAxis = ValidateValue(p["whiteAxis"], point->whiteAxis).asInt();
	point->whiteDistance = ValidateValue(p["whiteDistance"], point->whiteDistance).asFloat();
	point->whiteRotation = ValidateValue(p["whiteRotation"], point->whiteRotation).asFloat();
	point->whiteRotationX = ValidateValue(p["whiteRotationX"], point->whiteRotationX).asFloat();
	point->whiteLineCount = ValidateValue(p["whiteLineCount"], point->whiteLineCount).asInt();
	point->whiteLineSpacing = ValidateValue(p["whiteLineSpacing"], point->whiteLineSpacing).asFloat();
	point->whiteLineInclination = ValidateValue(p["whiteLineInclination"], point->whiteLineInclination).asInt();
	point->whiteLineInclinationDist = ValidateValue(p["whiteLineInclinationDist"], point->whiteLineInclinationDist).asFloat();

	point->whiteCoronaOffsets.clear();
	if (p["whiteCoronaOffsets"].isArray())
		for (int i = 0; i < (int)p["whiteCoronaOffsets"].size(); i++)
			point->whiteCoronaOffsets.push_back(ValidateCVector(p["whiteCoronaOffsets"][i], CVector(0, 0, 0)));
	point->EnsureWhiteCoronaCount();

	// direcao individual do ponto (mobile: FRONT, BOTH, BACK, SIDES -- BOTH = usa a do grupo)
	{
		int dir = ValidateValue(p["customDirection"], (int)eSirenDirection::BOTH).asInt();
		point->customDirection = (dir >= 0 && dir <= 3) ? (eSirenDirection)dir : eSirenDirection::BOTH;
	}

	// rotator: o mobile escolhe o objeto que gira por nome (rotateObject.object)
	Json::Value ro = p["rotateObject"];
	if (ro.isObject())
	{
		std::string obj = ValidateValue(ro["object"], std::string("[none]")).asString();
		if (!obj.empty() && obj != "[none]")
		{
			point->rotateObject.rotate = true;
			point->rotateObject.object = obj;
			point->rotateObject.speed = ValidateValue(ro["speed"], point->rotateObject.speed).asFloat();
			point->rotateObject.axis = (eRotateObjectAxis)std::clamp(ValidateValue(ro["axis"], (int)point->rotateObject.axis).asInt(), 0, 2);
			point->rotateObject.rotateAlways = ValidateValue(ro["rotateAlways"], false).asBool();
			point->rotateObject.directionFix = ValidateValue(ro["directionFix"], 0.0f).asFloat();
			point->rotateObject.mode = ValidateValue(ro["mode"], 0).asInt() == 1 ? eRotateMode::OSCILLATE : eRotateMode::CONTINUOUS;
			point->rotateObject.oscillationAngle = ValidateValue(ro["oscillationAngle"], 90.0f).asFloat();
		}
	}

	// ---- sombra (APROXIMADA: no mobile e por grupo, no PC e por ponto) ----
	bool groupShadow = ValidateValue(g["renderShadow"], false).asBool();
	bool allLeds = ValidateValue(g["shadowAllLeds"], false).asBool();
	int edgePair = ValidateValue(g["shadowEdgePair"], 0).asInt();

	bool usePointShadow = ValidateValue(p["useCustomShadow"], false).asBool();
	const Json::Value& sv = usePointShadow ? p : g;

	bool shadowOn = false;
	if (usePointShadow) shadowOn = ValidateValue(p["renderShadow"], true).asBool();
	else if (groupShadow) shadowOn = allLeds || edgePair <= 0 || (index == edgePair - 1) || (index == total - edgePair);

	point->shadow.enabled = shadowOn;
	point->shadow.textureIndex = std::clamp(ValidateValue(sv["shadowTexture"], 3).asInt() - 1, 0, LightGroupShadows::NUM_OF_SHADOWS - 1);
	point->shadow.intensity = std::clamp(ValidateValue(sv["shadowIntensity"], 0.8f).asFloat(), 0.0f, 1.0f);
	float size = ValidateValue(sv["shadowSize"], 3.0f).asFloat();
	point->shadow.width = size;
	point->shadow.height = size;
	point->shadow.position = CVector(ValidateValue(sv["shadowPositionX"], 0.0f).asFloat(), ValidateValue(sv["shadowPositionY"], 0.0f).asFloat(), 0.0f);
	point->shadow.angle = ValidateValue(sv["shadowRotation"], 0.0f).asFloat();
}

void MobileImport::ReadLightGroup(LightGroup* lg, const Json::Value& value)
{
	Json::Value g = value;

	Log::file << "[MobileImport] Converting mobile lightGroup (" << g["points"].size() << " points)" << std::endl;

	lg->name = "Mobile LightGroup";

	lg->position = ValidateCVector(g["offset"], lg->position);
	lg->distance = ValidateValue(g["distance"], lg->distance).asFloat();
	lg->curve = ValidateValue(g["curve"], lg->curve).asFloat();
	lg->color1 = ValidateColor(g["color1"], lg->color1);
	lg->color2 = ValidateColor(g["color2"], lg->color2);
	lg->color3 = ValidateColor(g["color3"], lg->color3);
	lg->patternOffset = ValidateValue(g["patternOffset"], lg->patternOffset).asInt();
	lg->size = ValidateValue(g["radius"], lg->size).asFloat();

	// texturas da corona: mesmo ID do mobile (o mobile tem IDs extras 10-30 que nao existem no PC)
	lg->type = (eCoronaType)CoronaTextures::ClampId(ValidateValue(g["coronaTexture"], (int)lg->type).asInt());
	lg->smallWhiteCoronaType = (eCoronaType)CoronaTextures::ClampId(ValidateValue(g["smallWhiteCoronaTexture"], (int)lg->smallWhiteCoronaType).asInt());

	lg->freezeLights = ValidateValue(g["freezeLights"], lg->freezeLights).asBool();
	lg->alwaysEnabled = ValidateValue(g["alwaysEnabled"], lg->alwaysEnabled).asBool();

	// ponto branco do grupo
	lg->useSmallWhiteCorona = ValidateValue(g["useSmallWhiteCorona"], lg->useSmallWhiteCorona).asBool();
	lg->smallWhiteCoronaScale = ValidateValue(g["smallWhiteCoronaScale"], lg->smallWhiteCoronaScale).asFloat();
	lg->smallWhiteCoronaColor = ValidateColor(g["smallWhiteCoronaColor"], lg->smallWhiteCoronaColor);

	// flare
	bool useFlare = ValidateValue(g["useFlare"], false).asBool();
	lg->flareType = useFlare ? eCoronaFlareType::FLARETYPE_HEADLIGHTS : eCoronaFlareType::FLARETYPE_NONE;
	lg->flareIntensity = std::clamp(ValidateValue(g["flareIntensity"], lg->flareIntensity).asFloat(), 0.0f, 1.0f);
	lg->flareDistance = std::clamp(ValidateValue(g["flareDistance"], lg->flareDistance).asFloat(), 0.0f, 1000.0f);

	// luz no ambiente (mobile: point light) ~ reflexo do PC
	lg->reflect = ValidateValue(g["renderPointLight"], false).asBool();
	lg->reflectionIntensity = std::clamp(ValidateValue(g["pointLightIntensity"], lg->reflectionIntensity).asFloat(), 0.0f, 1.0f);
	lg->reflectionDistance = std::clamp(ValidateValue(g["pointLightDistance"], lg->reflectionDistance).asFloat(), 0.0f, 50.0f);

	// direcao (mobile e PC: FRONT, BOTH, BACK, SIDES)
	int dir = ValidateValue(g["direction"], (int)eSirenDirection::BOTH).asInt();
	lg->direction = (dir >= 0 && dir <= 3) ? (eSirenDirection)dir : eSirenDirection::BOTH;

	// LEDs
	auto& lb = lg->lightbarSettings;
	lb.useLightbarLeds = ValidateValue(g["useLightbarLEDs"], false).asBool();
	lb.startIndex = std::max(0, ValidateValue(g["lightbarLEDStartIndex"], 1).asInt());
	lb.useNormalLeds = ValidateValue(g["useNormalLEDs"], false).asBool();
	lb.normalStartIndex = std::max(0, ValidateValue(g["normalLEDStartIndex"], 1).asInt());
	lb.ledOnColor = ValidateColor(g["ledColor1Enabled"], CRGBA(255, 255, 255));
	lb.ledOnColor2 = ValidateColor(g["ledColor2Enabled"], CRGBA(255, 255, 255));
	lb.ledOnColor3 = ValidateColor(g["ledColor3Enabled"], CRGBA(255, 255, 255));
	lb.ledOffColor = ValidateColor(g["ledColorDisabled"], CRGBA(0, 0, 0));

	// pontos (depois dos LEDs: o rotate object depende deles)
	int total = (int)g["points"].size();
	for (int i = 0; i < total; i++)
	{
		Point* point = lg->AddPoint();
		ReadPoint(point, g["points"][i], lg, i, total, g);
	}

	// patterns: mobile = { "id": true/false }, PC = lista com tempo de cada um
	if (g["patterns"].isObject())
	{
		for (auto& id : g["patterns"].getMemberNames())
		{
			if (!g["patterns"][id].asBool()) continue;

			Pattern* pattern = Patterns::GetPatternByFileName(id);
			if (!pattern || pattern->steps.empty())
			{
				Log::file << "[MobileImport] Pattern '" << id << "' not found, ignoring" << std::endl;
				continue;
			}
			lg->AddPatternCycleStep(pattern, MOBILE_PATTERN_TIME);
		}
	}

	if (lg->patternCycleSteps.size() == 0)
		lg->FindNewPatterns();
}

int MobileImport::ImportVehicleFile(int modelId, const std::string& path)
{
	Json::Value value;
	{
		std::ifstream file(path);
		Json::Reader reader;
		if (!reader.parse(file, value, true))
		{
			Log::file << "[MobileImport] Could not parse " << path << std::endl;
			return 0;
		}
	}

	int created = 0;
	for (int i = 0; i < (int)value["lightGroups"].size(); i++)
	{
		LightGroup* lightGroup = LightGroups::CreateLightGroup(modelId, "");
		lightGroup->FromJSON(value["lightGroups"][i]);
		lightGroup->name = "Mobile " + std::to_string(i + 1);
		created++;
	}

	Log::file << "[MobileImport] Imported " << created << " lightGroups for model " << modelId << std::endl;
	return created;
}
