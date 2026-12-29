#pragma once

# define M_PI           3.14159265358979323846  /* pi */

#include "plugin.h"

#include "CMessages.h"
#include "CFont.h"
#include "CSprite.h"
#include "CCoronas.h"
#include "CGeneral.h"
#include "CTimer.h"

#include "extensions/ScriptCommands.h"

#include "json/json.h"

#include "map"

using namespace plugin;

/*
#include "log/Log.h"
#include "input/Input.h"
#include "menu/Menu.h"
#include "localization/Localization.h"
#include "TestHelper.h"
*/

/*

sprintf(buffer, "%d", a);
MessageBox(HWND_DESKTOP, buffer, "", MB_ICONERROR);

*/

static float GetFullScreenSizeX() { return 1024.0f; }
static float GetFullScreenSizeY() { return 768.0f; }

static float ScreenX(float x) { return (x * (SCREEN_COORD_CENTER_X * 2)) / GetFullScreenSizeX(); }
static float ScreenY(float y) { return (y * (SCREEN_COORD_CENTER_Y * 2)) / GetFullScreenSizeY(); }

static unsigned char ucharIntensity(unsigned char uc, float intensity) {
	return (unsigned char)std::clamp((int)round(((float)uc) * intensity), 0, 255);
}

static CVector2D WorldToScreen(CVector position) {
	RwV3d rwp = { position.x, position.y, position.z };
	RwV3d screenCoors; float w, h;

	CSprite::CalcScreenCoors(rwp, &screenCoors, &w, &h, true, true);

	return CVector2D(screenCoors.x, screenCoors.y);
}

static void DrawWorldText(char* text, CVector position, CRGBA color = CRGBA(255, 255, 255, 255)) {
	CFont::SetOrientation(ALIGN_CENTER);
	CFont::SetColor(color);
	CFont::SetDropShadowPosition(1);
	CFont::SetBackground(false, false);
	CFont::SetWrapx(500.0);
	CFont::SetScale(0.5 * 0.7f, 1.0 * 0.7f);
	CFont::SetFontStyle(FONT_SUBTITLES);
	CFont::SetProportional(true);

	RwV3d rwp = { position.x, position.y, position.z };
	RwV3d screenCoors; float w, h;

	CSprite::CalcScreenCoors(rwp, &screenCoors, &w, &h, true, true);
	CFont::PrintString(screenCoors.x, screenCoors.y, text);
}

static void DrawScreenText(char* text, CVector2D position, CRGBA color = CRGBA(0, 255, 0, 255)) {
	CFont::SetOrientation(ALIGN_CENTER);
	CFont::SetColor(color);
	CFont::SetDropShadowPosition(1);
	CFont::SetBackground(false, false);
	CFont::SetWrapx(500.0);
	CFont::SetScale(0.5 * 0.7f, 1.0 * 0.7f);
	CFont::SetFontStyle(FONT_SUBTITLES);
	CFont::SetProportional(true);

	CFont::PrintString(position.x, position.y, text);
}

static void DrawScreenTextStr(std::string text, CVector2D position, CRGBA color = CRGBA(0, 255, 0, 255)) {
	char buffer[1024];
	sprintf(buffer, "%s", text.c_str());
	DrawScreenText(buffer, position, color);
}


static CVector CVectorLerp(CVector A, CVector B, float t) {
	return A * t + B * (1.f - t);
}

static CRGBA CRGBALerp(CRGBA color1, CRGBA color2, float t) {
	CRGBA color;
	color.r = (unsigned char)(color1.r + ((color2.r - color1.r) * t));
	color.g = (unsigned char)(color1.g + ((color2.g - color1.g) * t));
	color.b = (unsigned char)(color1.b + ((color2.b - color1.b) * t));
	color.a = 255;
	return color;
}

static float DistanceBetweenPoints(const CVector& a, const CVector& b)
{
	return (a - b).Magnitude();
}

static float TotalDistanceBetweenPoints(std::vector<CVector> points) {
	float totalDistance = 0.0f;
	for (size_t i = 0; i < points.size() - 1; i++)
		totalDistance += DistanceBetweenPoints(points[i], points[i + 1]);
	return totalDistance;
}

static CVector PointInLines(std::vector<CVector> points, float position) {
	static char buffer[512];

	float totalDistance = TotalDistanceBetweenPoints(points);

	float distance = 0.0f;
	float toLerp = 0.0f;

	int point = -1;

	while (distance < position && point < (int)points.size() - 1)
	{
		point++;

		float len = DistanceBetweenPoints(points[point], points[point + 1]);

		toLerp = (position - distance) / len;

		//sprintf(buffer, "point %d; position %.2f; distance %.2f; len %.2f; toLerp %.2f", point, position, distance, len, toLerp);
		//MessageBox(HWND_DESKTOP, buffer, "", MB_ICONERROR);

		distance += len;
	}

	if (point == -1) return points[0];

	return CVectorLerp(points[point + 1], points[point], toLerp);
}

static Json::Value ColorToJSON(CRGBA color) {
	Json::Value json;
	json["r"] = color.r;
	json["g"] = color.g;
	json["b"] = color.b;
	json["a"] = color.a;
	return json;
}

static CRGBA ColorFromJSON(Json::Value json) {
	CRGBA color;
	color.r = json["r"].asInt();
	color.g = json["g"].asInt();
	color.b = json["b"].asInt();
	// igual ao mobile: sem o campo "a" a cor fica opaca (antes ficava invisivel, a = 0)
	color.a = json["a"].empty() ? 255 : json["a"].asInt();
	return color;
}

// Leitura tolerante de cor (usada nos patterns multicor e nos JSON do mobile).
// Aceita: {"r":255,"g":0,"b":0,"a":255} | [255,0,0] / [255,0,0,255] | "#RRGGBB" / "#RRGGBBAA"
// Se o valor nao for reconhecido, devolve defaultValue.
static int ColorChannelFromJSON(const Json::Value& v, int defaultValue) {
	if (v.isNumeric()) return std::clamp(v.asInt(), 0, 255);
	if (v.isString()) return std::clamp(atoi(v.asString().c_str()), 0, 255);
	return defaultValue;
}

static CRGBA ColorFromJSONFlexible(const Json::Value& json, CRGBA defaultValue) {
	if (json.isNull()) return defaultValue;

	if (json.isObject()) {
		if (!json.isMember("r") && !json.isMember("g") && !json.isMember("b")) return defaultValue;

		CRGBA color(0, 0, 0, 255);
		color.r = (unsigned char)ColorChannelFromJSON(json["r"], 0);
		color.g = (unsigned char)ColorChannelFromJSON(json["g"], 0);
		color.b = (unsigned char)ColorChannelFromJSON(json["b"], 0);
		color.a = (unsigned char)ColorChannelFromJSON(json["a"], 255);
		return color;
	}

	if (json.isArray() && json.size() >= 3) {
		CRGBA color(0, 0, 0, 255);
		color.r = (unsigned char)ColorChannelFromJSON(json[0u], 0);
		color.g = (unsigned char)ColorChannelFromJSON(json[1u], 0);
		color.b = (unsigned char)ColorChannelFromJSON(json[2u], 0);
		color.a = (unsigned char)ColorChannelFromJSON(json.size() > 3 ? json[3u] : Json::Value(255), 255);
		return color;
	}

	if (json.isString()) {
		std::string hex = json.asString();
		if (!hex.empty() && hex[0] == '#') hex = hex.substr(1);
		if (hex.size() == 6 || hex.size() == 8) {
			for (char ch : hex) if (!isxdigit((unsigned char)ch)) return defaultValue;
			auto byteAt = [&hex](size_t i) { return (unsigned char)strtoul(hex.substr(i, 2).c_str(), nullptr, 16); };
			CRGBA color(0, 0, 0, 255);
			color.r = byteAt(0);
			color.g = byteAt(2);
			color.b = byteAt(4);
			if (hex.size() == 8) color.a = byteAt(6);
			return color;
		}
	}

	return defaultValue;
}

static Json::Value CVectorToJSON(CVector vec) {
	Json::Value json;
	json["x"] = vec.x;
	json["y"] = vec.y;
	json["z"] = vec.z;
	return json;
}

static CVector CVectorFromJSON(Json::Value json) {
	CVector vec;
	vec.x = json["x"].asFloat();
	vec.y = json["y"].asFloat();
	vec.z = json["z"].asFloat();
	return vec;
}

static std::string FormatCVector(CVector vec) {
	return std::to_string(vec.x) + ", " + std::to_string(vec.y) + ", " + std::to_string(vec.z);
}

static char* (*GetFrameNodeName)(RwFrame* frame) = (char* (*)(RwFrame*))0x72FB30;

static CVector GetFrameNodePosition(RwFrame* frame) {
	return { frame->modelling.pos.x, frame->modelling.pos.y, frame->modelling.pos.z };
}

static double GetAngleBetweenVectors(CVector v1, CVector v2, CVector v3) {
	double v12 = sqrt(pow(v1.x - v2.x, 2) + pow(v1.y - v2.y, 2));
	double v13 = sqrt(pow(v1.x - v3.x, 2) + pow(v1.y - v3.y, 2));
	double v23 = sqrt(pow(v2.x - v3.x, 2) + pow(v2.y - v3.y, 2));
	return acos((pow(v12, 2) + pow(v13, 2) - pow(v23, 2)) / (2 * (v12 * v13)));
}

// Angulo com sinal (graus, -180..180) entre os vetores AB e BC no plano XY (igual ao mobile)
static float calculateAngleVec2D(const CVector2D& A, const CVector2D& B, const CVector2D& C) {
	CVector2D AB(B.x - A.x, B.y - A.y);
	CVector2D BC(C.x - B.x, C.y - B.y);

	float angleAB = std::atan2(AB.y, AB.x);
	float angleBC = std::atan2(BC.y, BC.x);

	float angle = (angleBC - angleAB) * 180.0f / 3.14159265358979323846f;

	if (angle > 180.0f) angle -= 360.0f;
	else if (angle < -180.0f) angle += 360.0f;

	return angle;
}

static CVector RotateVectorAroundZ(CVector vector, float angleRadians) {
	float cosTheta = cosf(angleRadians);
	float sinTheta = sinf(angleRadians);

	CVector rotatedVector = CVector(0, 0, 0);
	rotatedVector.x = vector.x * cosTheta - vector.y * sinTheta;
	rotatedVector.y = vector.x * sinTheta + vector.y * cosTheta;
	rotatedVector.z = vector.z;
	return rotatedVector;
}

// Intensidade do rotator pelo angulo (radianos), igual ao mobile
static float GetRotatorIntensityFromAngle(float angle)
{
	const float halfPi = 3.14159265358979323846f / 2.0f;
	if (angle > halfPi)
		return std::clamp((angle - halfPi) / halfPi, 0.0f, 1.0f);
	return 0.0f;
}

template<class T>
static Json::Value ValidateValue(Json::Value value, T defaultValue)
{
	if (value.empty()) return defaultValue;
	return value;
}

static CVector ValidateCVector(Json::Value value, CVector defaultValue)
{
	if (value.empty()) return defaultValue;
	return CVectorFromJSON(value);
}

static CRGBA ValidateColor(Json::Value value, CRGBA defaultValue)
{
	if (value.empty()) return defaultValue;
	return ColorFromJSON(value);
}

static std::string ToUpper(std::string data) {
	std::for_each(data.begin(), data.end(), [](char& c) {
		c = ::toupper(c);
		});
	return data;
}

static std::string ToLower(std::string data) {
	std::for_each(data.begin(), data.end(), [](char& c) {
		c = ::tolower(c);
		});
	return data;
}

static float CVector2D_MagnitudeSqr(CVector2D* vec2d) {
	return vec2d->x * vec2d->x + vec2d->y * vec2d->y;
}

static void CVector2D_Normalize(CVector2D* vec2d) {
	float sq = CVector2D_MagnitudeSqr(vec2d);
	if (sq > 0.0f) {
		float invsqrt = 1.0f / sqrt(sq);
		vec2d->x *= invsqrt;
		vec2d->y *= invsqrt;
	}
	else
		vec2d->x = 0.0f;
}

static CVector* GetForward(CPlaceable* placeable) {
	return (CVector*)&placeable->m_matrix->up;
}

static void CVector2D_Rotate(CVector2D* vec2d, float ang) {
	ang = (float)(-ang * (M_PI / 180));
	auto cos = std::cos(ang);
	auto sin = std::sin(ang);

	auto x = std::round(10000 * (vec2d->x * cos - vec2d->y * sin)) / 10000;
	auto y = std::round(10000 * (vec2d->x * sin + vec2d->y * cos)) / 10000;

	vec2d->x = x;
	vec2d->y = y;
};

template <typename T>
static std::string join(const T& v, const std::string& delim) {
	std::ostringstream s;
	for (const auto& i : v) {
		if (&i != &v[0]) {
			s << delim;
		}
		s << i;
	}
	return s.str();
}

static bool ends_with(std::string const& value, std::string const& ending)
{
	if (ending.size() > value.size()) return false;
	return std::equal(ending.rbegin(), ending.rend(), value.rbegin());
}

static bool starts_with(std::string const& value, std::string const& starting)
{
	if (starting.size() > value.size()) return false;
	return std::equal(starting.rend(), starting.rbegin(), value.rbegin());
}
