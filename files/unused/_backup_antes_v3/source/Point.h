#pragma once

#include "pch.h"

#include "LightGroupShadow.h"
#include "LightGroupRotateObject.h"

enum class eSirenPosition {
	LEFT,
	MIDDLE,
	RIGHT
};

enum class eSirenDirection {
	FRONT,
	BOTH,
	BACK,
	SIDES // so aparece de lado (alcance em settings: side_lights_visible_range)
};

class Point {
public:
	std::string name = "";
	CVector position = CVector(0, 0, 0);
	std::string object = "";

	// Direcao individual deste ponto. BOTH = usa a direcao do grupo (igual ao mobile).
	eSirenDirection customDirection = eSirenDirection::BOTH;

	bool useCustomColor = false;
	CRGBA customColor = CRGBA(255, 255, 0);

	CRGBA disabledColor = CRGBA(0, 0, 0, 255);

	// Cor individual do LED (objeto 3D / lightbar-led-N / led-N) deste ponto.
	//   useCustomEnabledColor = liga a cor individual
	//   enabledColor          = cor do LED aceso     (mobile: customLedColor_on)
	//   disabledColor         = cor do LED apagado   (mobile: customLedColor_off)
	bool useCustomEnabledColor = false;
	CRGBA enabledColor = CRGBA(255, 255, 255);

	// ---------------------------------------------------------------
	// Ponto branco (small white corona) INDIVIDUAL deste ponto
	// (so aparece se o grupo estiver com "usar corona branca" ligado)
	// ---------------------------------------------------------------
	bool useCustomWhiteCoronaColor = false;               // liga a cor individual do ponto branco
	CRGBA customWhiteCoronaColor = CRGBA(255, 255, 255);  // cor individual do ponto branco
	float whiteCoronaScale = 1.0f;                        // tamanho individual (multiplica o tamanho do grupo)

	int whiteCoronaCount = 1;                             // quantos pontos brancos neste ponto
	std::vector<CVector> whiteCoronaOffsets;              // posicao de cada ponto branco (relativa ao ponto)
	int whiteAxis = 0;                                    // 0 = horizontal (X), 1 = vertical (Z), 2 = frontal (Y)
	float whiteDistance = 0.15f;                          // distancia entre os pontos brancos
	float whiteRotation = 0.0f;                           // rotacao Z (graus)
	float whiteRotationX = 0.0f;                          // rotacao X (graus)
	int whiteLineCount = 1;                               // linhas paralelas de pontos brancos
	float whiteLineSpacing = 0.15f;                       // espacamento entre as linhas
	int whiteLineInclination = 0;                         // 0 = nenhuma, 1 = frontal (Y), 2 = lados (X)
	float whiteLineInclinationDist = 0.0f;                // distancia da inclinacao

	LightGroupShadow shadow;

	LightGroupRotateObject rotateObject;

	eSirenPosition sirenPosition = eSirenPosition::LEFT;

	/*
	CRGBA GetColor(PatternStep* step) {
		switch (sirenPosition)
		{
		case eSirenPosition::LEFT:
			return step->leftColor;
		case eSirenPosition::MIDDLE:
			return step->middleColor;
		case eSirenPosition::RIGHT:
			return step->rightColor;
		}
		return NULL;
	}
	*/

	// ---------------------------------------------------------------
	// Layout dos pontos brancos (mesma matematica do mobile)
	// ---------------------------------------------------------------

	int GetTotalWhiteCoronaCount() const
	{
		int lines = whiteLineCount < 1 ? 1 : whiteLineCount;
		int per = whiteCoronaCount < 1 ? 1 : whiteCoronaCount;
		return per * lines;
	}

	void EnsureWhiteCoronaCount()
	{
		if (whiteCoronaCount < 1) whiteCoronaCount = 1;
		if (whiteCoronaCount > 100) whiteCoronaCount = 100;
		if (whiteLineCount < 1) whiteLineCount = 1;
		if (whiteLineCount > 20) whiteLineCount = 20;
		if (whiteLineSpacing < 0.0f) whiteLineSpacing = 0.0f;
		int total = GetTotalWhiteCoronaCount();
		while ((int)whiteCoronaOffsets.size() < total)
			whiteCoronaOffsets.push_back(CVector(0.0f, 0.0f, 0.0f));
		while ((int)whiteCoronaOffsets.size() > total)
			whiteCoronaOffsets.pop_back();
	}

	// Grade de N pontos x M linhas + inclinacao + rotacao em torno do centro.
	// Horizontal: pontos no X, linhas no Z. Vertical: pontos no Z, linhas no X. Frontal: pontos no Y, linhas no Z.
	void ApplyWhitePointLineLayout()
	{
		EnsureWhiteCoronaCount();
		if (whiteDistance < 0.0f) whiteDistance = 0.0f;
		if (whiteAxis < 0) whiteAxis = 0;
		if (whiteAxis > 2) whiteAxis = 2;
		if (whiteLineInclination < 0) whiteLineInclination = 0;
		if (whiteLineInclination > 2) whiteLineInclination = 2;

		int n = whiteCoronaCount < 1 ? 1 : whiteCoronaCount;
		int lines = whiteLineCount < 1 ? 1 : whiteLineCount;

		whiteCoronaOffsets.clear();
		whiteCoronaOffsets.reserve((size_t)(n * lines));

		float half = (n > 1) ? (whiteDistance * 0.5f * (float)(n - 1)) : 0.0f;
		float halfL = (lines > 1) ? (whiteLineSpacing * 0.5f * (float)(lines - 1)) : 0.0f;
		float halfInc = (lines > 1) ? (whiteLineInclinationDist * 0.5f * (float)(lines - 1)) : 0.0f;

		for (int line = 0; line < lines; line++)
		{
			float lineOff = -halfL + whiteLineSpacing * (float)line;
			float incOff = 0.0f;
			if (whiteLineInclination != 0 && lines > 1)
				incOff = -halfInc + whiteLineInclinationDist * (float)line;

			for (int i = 0; i < n; i++)
			{
				float d = -half + whiteDistance * (float)i;
				float x = 0.0f, y = 0.0f, z = 0.0f;

				if (whiteAxis == 1) { x = lineOff; z = d; }      // vertical
				else if (whiteAxis == 2) { y = d; z = lineOff; } // frontal
				else { x = d; z = lineOff; }                     // horizontal

				if (whiteLineInclination == 1) y += incOff;      // frontal
				else if (whiteLineInclination == 2) x += incOff; // lados

				whiteCoronaOffsets.push_back(CVector(x, y, z));
			}
		}

		if ((whiteRotation != 0.0f || whiteRotationX != 0.0f) && !whiteCoronaOffsets.empty())
		{
			const float kPi = 3.14159265358979323846f;

			float cx = 0.0f, cy = 0.0f, cz = 0.0f;
			const size_t nPts = whiteCoronaOffsets.size();
			for (size_t i = 0; i < nPts; i++)
			{
				cx += whiteCoronaOffsets[i].x;
				cy += whiteCoronaOffsets[i].y;
				cz += whiteCoronaOffsets[i].z;
			}
			cx /= (float)nPts;
			cy /= (float)nPts;
			cz /= (float)nPts;

			if (whiteRotation != 0.0f)
			{
				float rad = whiteRotation * kPi / 180.0f;
				float c = cosf(rad);
				float s = sinf(rad);
				for (size_t i = 0; i < nPts; i++)
				{
					float ox = whiteCoronaOffsets[i].x - cx;
					float oy = whiteCoronaOffsets[i].y - cy;
					float oz = whiteCoronaOffsets[i].z - cz;
					if (whiteAxis == 1)
					{
						float y2 = oy * c - oz * s;
						float z2 = oy * s + oz * c;
						whiteCoronaOffsets[i] = CVector(cx + ox, cy + y2, cz + z2);
					}
					else
					{
						float x2 = ox * c - oy * s;
						float y2 = ox * s + oy * c;
						whiteCoronaOffsets[i] = CVector(cx + x2, cy + y2, cz + oz);
					}
				}
			}

			if (whiteRotationX != 0.0f)
			{
				float radX = whiteRotationX * kPi / 180.0f;
				float cX = cosf(radX);
				float sX = sinf(radX);
				for (size_t i = 0; i < nPts; i++)
				{
					float ox = whiteCoronaOffsets[i].x - cx;
					float oy = whiteCoronaOffsets[i].y - cy;
					float oz = whiteCoronaOffsets[i].z - cz;
					if (whiteAxis == 1)
					{
						float x2 = ox * cX - oy * sX;
						float y2 = ox * sX + oy * cX;
						whiteCoronaOffsets[i] = CVector(cx + x2, cy + y2, cz + oz);
					}
					else
					{
						float y2 = oy * cX - oz * sX;
						float z2 = oy * sX + oz * cX;
						whiteCoronaOffsets[i] = CVector(cx + ox, cy + y2, cz + z2);
					}
				}
			}
		}
	}

	// Copia SO o layout dos pontos brancos (quantidade, orientacao, distancia, rotacao, linhas, inclinacao, tamanho).
	// A cor individual do destino nao e alterada. (igual ao mobile)
	void CopyWhiteLayoutFrom(const Point* src)
	{
		if (!src || src == this) return;
		whiteCoronaCount = std::clamp(src->whiteCoronaCount, 1, 100);
		whiteAxis = src->whiteAxis;
		whiteDistance = src->whiteDistance < 0.0f ? 0.0f : src->whiteDistance;
		whiteRotation = std::clamp(src->whiteRotation, -360.0f, 360.0f);
		whiteRotationX = std::clamp(src->whiteRotationX, -360.0f, 360.0f);
		whiteLineCount = src->whiteLineCount < 1 ? 1 : src->whiteLineCount;
		whiteLineSpacing = src->whiteLineSpacing < 0.0f ? 0.0f : src->whiteLineSpacing;
		whiteCoronaScale = src->whiteCoronaScale;
		whiteLineInclination = std::clamp(src->whiteLineInclination, 0, 2);
		whiteLineInclinationDist = src->whiteLineInclinationDist;
		ApplyWhitePointLineLayout();
	}

	bool GetIsEnabled(PatternStep* step, int index) {
		if (index >= (int)step->values.size()) return false;
		return step->values[index] == 1;
	}

	Json::Value ToJSON() {
		Json::Value value = Json::objectValue;

		value["name"] = name;
		value["position"] = CVectorToJSON(position);
		value["object"] = object;

		value["useCustomColor"] = useCustomColor;
		value["customColor"] = ColorToJSON(customColor);

		value["disabledColor"] = ColorToJSON(disabledColor);

		value["customDirection"] = (int)customDirection;
		value["useCustomEnabledColor"] = useCustomEnabledColor;
		value["enabledColor"] = ColorToJSON(enabledColor);

		value["useCustomWhiteCoronaColor"] = useCustomWhiteCoronaColor;
		value["customWhiteCoronaColor"] = ColorToJSON(customWhiteCoronaColor);
		value["whiteCoronaScale"] = whiteCoronaScale;
		value["whiteCoronaCount"] = whiteCoronaCount;
		value["whiteAxis"] = whiteAxis;
		value["whiteDistance"] = whiteDistance;
		value["whiteRotation"] = whiteRotation;
		value["whiteRotationX"] = whiteRotationX;
		value["whiteLineCount"] = whiteLineCount;
		value["whiteLineSpacing"] = whiteLineSpacing;
		value["whiteLineInclination"] = whiteLineInclination;
		value["whiteLineInclinationDist"] = whiteLineInclinationDist;

		Json::Value whiteOffsetsValue = Json::arrayValue;
		for (auto& offset : whiteCoronaOffsets)
			whiteOffsetsValue.append(CVectorToJSON(offset));
		value["whiteCoronaOffsets"] = whiteOffsetsValue;

		Json::Value shadowValue = Json::objectValue;
		shadowValue["enabled"] = shadow.enabled;
		shadowValue["textureIndex"] = shadow.textureIndex;
		shadowValue["position"] = CVectorToJSON(shadow.position);
		shadowValue["angle"] = shadow.angle;
		shadowValue["width"] = shadow.width;
		shadowValue["height"] = shadow.height;
		shadowValue["intensity"] = shadow.intensity;
		shadowValue["rotate"] = shadow.rotate;
		shadowValue["rotateOffsetPos"] = shadow.rotateOffsetPos;
		shadowValue["rotateOffsetAngle"] = shadow.rotateOffsetAngle;
		value["shadow"] = shadowValue;

		Json::Value rotateObjectValue = Json::objectValue;
		rotateObjectValue["rotate"] = rotateObject.rotate;
		rotateObjectValue["rotateAlways"] = rotateObject.rotateAlways;
		rotateObjectValue["speed"] = rotateObject.speed;
		rotateObjectValue["axis"] = (int)rotateObject.axis;
		rotateObjectValue["object"] = rotateObject.object;
		rotateObjectValue["directionFix"] = rotateObject.directionFix;
		rotateObjectValue["mode"] = (int)rotateObject.mode;
		rotateObjectValue["oscillationAngle"] = rotateObject.oscillationAngle;
		value["rotateObject"] = rotateObjectValue;

		value["sirenPosition"] = (int)sirenPosition;

		return value;
	}

	void FromJSON(Json::Value value) {
		name = value["name"].asString();
		position = CVectorFromJSON(value["position"]);
		object = value["object"].asString();

		useCustomColor = ValidateValue(value["useCustomColor"], useCustomColor).asBool();;
		customColor = ValidateColor(value["customColor"], customColor);

		disabledColor = ValidateColor(value["disabledColor"], disabledColor);

		useCustomEnabledColor = ValidateValue(value["useCustomEnabledColor"], useCustomEnabledColor).asBool();;
		enabledColor = ValidateColor(value["enabledColor"], enabledColor);

		{
			int dir = ValidateValue(value["customDirection"], (int)eSirenDirection::BOTH).asInt();
			customDirection = (dir >= 0 && dir <= 3) ? (eSirenDirection)dir : eSirenDirection::BOTH;
		}

		useCustomWhiteCoronaColor = ValidateValue(value["useCustomWhiteCoronaColor"], useCustomWhiteCoronaColor).asBool();
		customWhiteCoronaColor = ValidateColor(value["customWhiteCoronaColor"], customWhiteCoronaColor);
		whiteCoronaScale = ValidateValue(value["whiteCoronaScale"], whiteCoronaScale).asFloat();
		whiteCoronaCount = ValidateValue(value["whiteCoronaCount"], whiteCoronaCount).asInt();
		whiteAxis = ValidateValue(value["whiteAxis"], whiteAxis).asInt();
		whiteDistance = ValidateValue(value["whiteDistance"], whiteDistance).asFloat();
		whiteRotation = ValidateValue(value["whiteRotation"], whiteRotation).asFloat();
		whiteRotationX = ValidateValue(value["whiteRotationX"], whiteRotationX).asFloat();
		whiteLineCount = ValidateValue(value["whiteLineCount"], whiteLineCount).asInt();
		whiteLineSpacing = ValidateValue(value["whiteLineSpacing"], whiteLineSpacing).asFloat();
		whiteLineInclination = ValidateValue(value["whiteLineInclination"], whiteLineInclination).asInt();
		whiteLineInclinationDist = ValidateValue(value["whiteLineInclinationDist"], whiteLineInclinationDist).asFloat();

		whiteCoronaOffsets.clear();
		if (value["whiteCoronaOffsets"].isArray())
		{
			for (int i = 0; i < (int)value["whiteCoronaOffsets"].size(); i++)
				whiteCoronaOffsets.push_back(ValidateCVector(value["whiteCoronaOffsets"][i], CVector(0.0f, 0.0f, 0.0f)));
		}
		EnsureWhiteCoronaCount();

		Json::Value shadowValue = value["shadow"];
		if (!shadowValue.isNull())
		{
			shadow.enabled = shadowValue["enabled"].asBool();
			shadow.textureIndex = shadowValue["textureIndex"].asInt();
			shadow.position = CVectorFromJSON(shadowValue["position"]);
			shadow.angle = shadowValue["angle"].asFloat();
			shadow.width = shadowValue["width"].asFloat();
			shadow.height = shadowValue["height"].asFloat();
			shadow.intensity = ValidateValue(shadowValue["intensity"], shadow.intensity).asFloat();

			shadow.rotate = ValidateValue(shadowValue["rotate"], shadow.rotate).asBool();
			shadow.rotateOffsetPos = ValidateValue(shadowValue["rotateOffsetPos"], shadow.rotateOffsetPos).asFloat();
			shadow.rotateOffsetAngle = ValidateValue(shadowValue["rotateOffsetAngle"], shadow.rotateOffsetAngle).asFloat();
		}

		Json::Value rotateObjectValue = value["rotateObject"];
		if (!rotateObjectValue.isNull())
		{
			rotateObject.rotate = rotateObjectValue["rotate"].asBool();
			rotateObject.rotateAlways = rotateObjectValue["rotateAlways"].asBool();
			rotateObject.speed = rotateObjectValue["speed"].asFloat();
			rotateObject.axis = (eRotateObjectAxis)rotateObjectValue["axis"].asInt();

			// campos novos (rotator): arquivos antigos nao tem, entao mantem o padrao
			rotateObject.object = ValidateValue(rotateObjectValue["object"], rotateObject.object).asString();
			if (rotateObject.object == "[none]") rotateObject.object = "";
			rotateObject.directionFix = ValidateValue(rotateObjectValue["directionFix"], rotateObject.directionFix).asFloat();
			int rotateMode = ValidateValue(rotateObjectValue["mode"], (int)rotateObject.mode).asInt();
			rotateObject.mode = rotateMode == 1 ? eRotateMode::OSCILLATE : eRotateMode::CONTINUOUS;
			rotateObject.oscillationAngle = ValidateValue(rotateObjectValue["oscillationAngle"], rotateObject.oscillationAngle).asFloat();
		}

		sirenPosition = (eSirenPosition)value["sirenPosition"].asInt();
	}

	static double GetAngle(CVehicle* vehicle, CVector position) {
		double angle = GetAngleBetweenVectors(vehicle->TransformFromObjectSpace(CVector(position.x, 0, position.z)), vehicle->TransformFromObjectSpace(position), TheCamera.GetPosition());
		if (isnan(angle)) {
			angle = 0.0001;
		}
		return angle;
	}

	static double GetRadiusMultiplierByAngle(double currentDir, double startFadeDir, double offsetFadeDir) {
		double end = startFadeDir + offsetFadeDir;

		if (offsetFadeDir < 0) {
			if (currentDir < startFadeDir + offsetFadeDir) currentDir = startFadeDir + offsetFadeDir;
			if (currentDir > startFadeDir) currentDir = startFadeDir;
		}
		else {
			if (currentDir < startFadeDir) currentDir = startFadeDir;
			if (currentDir > startFadeDir + offsetFadeDir) currentDir = startFadeDir + offsetFadeDir;
		}

		return abs((currentDir - end) / offsetFadeDir);
	}

	// Direcao "lados" (igual ao mobile): visivel quando a camera esta dentro do alcance (graus),
	// com 10 graus de fade nas bordas. objectPos = posicao da corona no espaco do veiculo.
	static float GetSidesRadiusMultiplier(CVehicle* vehicle, CVector objectPos, float sideRange) {
		const float sideFade = 10.0f;

		CVector vehiclePos = vehicle->GetPosition();
		CVector vec1 = vehicle->TransformFromObjectSpace(CVector(-objectPos.x, 0.0f, 0.0f));
		CVector vec3 = TheCamera.GetPosition();

		float angle = calculateAngleVec2D(CVector2D(vec1.x, vec1.y), CVector2D(vehiclePos.x, vehiclePos.y), CVector2D(vec3.x, vec3.y));

		// no mobile os dois espelhamentos (esquerda/direita) se anulam: sempre -angulo
		float newAngle = -angle;

		float mult = 0.0f;
		if (newAngle >= -(sideRange + sideFade) && newAngle < -sideRange)
			mult = (newAngle + (sideRange + sideFade)) / sideFade;
		else if (newAngle >= -sideRange && newAngle <= sideRange)
			mult = 1.0f;
		else if (newAngle > sideRange && newAngle <= (sideRange + sideFade))
			mult = ((sideRange + sideFade) - newAngle) / sideFade;

		return std::clamp(mult, 0.0f, 1.0f);
	}

	float GetRadiusMultiplier(double angle, eSirenDirection direction, float positionY) {
		if (direction == eSirenDirection::BOTH) return 1.0f;
		if (direction == eSirenDirection::SIDES) return 1.0f; // tratado em GetSidesRadiusMultiplier

		eSirenDirection atDirection = positionY > 0 ? eSirenDirection::FRONT : eSirenDirection::BACK;

		double start_fadeout = 1.0f;
		double fadeout_offset = 0.6f;

		if (atDirection != direction) {
			start_fadeout += fadeout_offset;
			fadeout_offset *= -1;
		}

		return (float)GetRadiusMultiplierByAngle(angle, start_fadeout, fadeout_offset);
	}
};