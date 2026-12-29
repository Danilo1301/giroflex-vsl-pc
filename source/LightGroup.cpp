#include "pch.h"
#include "LightGroup.h"
#include "Settings.h"

Point* LightGroup::AddPoint()
{
    points.push_back(std::make_unique<Point>());
    Point* p = points.back().get();
    p->name = "Point " + std::to_string(points.size());
    p->ApplyWhiteLayout();
    return p;
}

void LightGroup::SetNumberOfPoints(int amount)
{
    amount = Clamp(amount, 0, 50);
    while ((int)points.size() > amount) points.pop_back();
    while ((int)points.size() < amount)
    {
        Point* p = AddPoint();
        // herda a aparencia do ponto anterior
        if (points.size() > 1)
        {
            const Point& prev = *points[points.size() - 2];
            p->CopyWhiteLayoutFrom(prev);
            p->hideCorona = prev.hideCorona;
        }
    }
    RemoveIncompatiblePatterns();
}

int LightGroup::PatternSize() const
{
    return isPositionLightGroup ? 3 : (int)points.size();
}

bool LightGroup::HasPattern(const std::string& pattern) const
{
    for (const auto& s : patternCycleSteps)
        if (SameText(s.pattern, pattern)) return true;
    return false;
}

void LightGroup::SetPattern(const std::string& pattern, bool enabled)
{
    if (enabled)
    {
        if (!HasPattern(pattern)) patternCycleSteps.push_back({ pattern, 0, false });
        return;
    }
    patternCycleSteps.erase(std::remove_if(patternCycleSteps.begin(), patternCycleSteps.end(),
        [&](const PatternCycleStep& s) { return SameText(s.pattern, pattern); }), patternCycleSteps.end());
}

void LightGroup::UseAllPatterns()
{
    patternCycleSteps.clear();
    for (Pattern* p : Patterns::Compatible(PatternSize()))
        patternCycleSteps.push_back({ p->name, 0, false });
}

void LightGroup::RemoveIncompatiblePatterns()
{
    const int size = PatternSize();
    patternCycleSteps.erase(std::remove_if(patternCycleSteps.begin(), patternCycleSteps.end(),
        [&](const PatternCycleStep& s) {
            Pattern* p = Patterns::Find(s.pattern);
            return !p || p->Size() != size;
        }), patternCycleSteps.end());
}

CVector LightGroup::PointOffset(int i) const
{
    const int n = (int)points.size();
    const Point& point = *points[i];
    CVector p(0, 0, 0);
    if (!pointsPositionFixed)
    {
        p.x = i * distance - (n - 1) * distance / 2.0f;
        // parabola: -(x^2 * curve) + len * curve * x
        p.y = -((float)i * i * curve) + (float)(n - 1) * curve * i;
    }
    return CVector(p.x + offset.x + point.position.x, p.y + offset.y + point.position.y, p.z + offset.z + point.position.z);
}

template <class V> void LightGroup::Fields(V& v)
{
    v("name", name); v("followDummy", followDummy); v("offset", offset); v("pointsPositionFixed", pointsPositionFixed);
    v("isPositionLightGroup", isPositionLightGroup); v("distance", distance); v("curve", curve);
    v.Enum("direction", direction, 3);
    v("color1", color1); v("color2", color2); v("color3", color3);
    v("radius", radius); v("coronaTexture", coronaTexture); v("coronaTextureName", coronaTextureName); v("nearClip", nearClip); v("lightSlotId", lightSlot);
    v("alwaysEnabled", alwaysEnabled); v("enableWithLights", enableWithLights); v("freezeLights", freezeLights);
    v("useSmallWhiteCorona", useSmallWhiteCorona); v("smallWhiteCoronaScale", smallWhiteCoronaScale);
    v("smallWhiteCoronaTexture", smallWhiteCoronaTexture); v("smallWhiteCoronaTextureName", smallWhiteCoronaTextureName); v("smallWhiteCoronaColor", smallWhiteCoronaColor);
    v("useFlare", useFlare); v("flareIntensity", flareIntensity); v("flareDistance", flareDistance);
    v("flareTexture", flareTexture);
    ground.Fields(v); v("shadowEdgePair", shadowEdgePair);
    v("renderPointLight", renderPointLight); v("pointLightIntensity", pointLightIntensity);
    v("pointLightDistance", pointLightDistance);
    v("experimentalReflection", realisticReflection); v("experimentalReflectionIntensity", reflIntensity);
    v("experimentalReflectionDistance", reflDistance);
    v("realisticReflectionOffsetX", reflOffset.x); v("realisticReflectionOffsetY", reflOffset.y);
    v("realisticReflectionOffsetZ", reflOffset.z);
    v("realisticReflectionScaleX", reflScaleX); v("realisticReflectionScaleY", reflScaleY);
    v("realisticReflectionDir1", reflDir1); v("realisticReflectionDir2", reflDir2);
    v("reflectionMinDistance", reflMinDistance);
    v("illuminateOwnVehicle", illuminateOwn); v("illuminateOwnVehicleIntensity", illuminateOwnIntensity);
    v("fadeEnabled", fade); v("fadeSpeed", fadeSpeed);
    v("smoothLedFade", smoothLedFade); v("smoothLedFadeSpeed", smoothLedFadeSpeed);
    v("rotate", rotate); v("rotateDistance", rotateDistance); v("rotateSpeed", rotateSpeed);
    v("rotateInverse", rotateInverse);
    v("useLightbarLEDs", leds.useLightbarLeds); v("lightbarLEDStartIndex", leds.lightbarStartIndex);
    v("lightbarLEDPrefix", leds.objectPrefix);
    v("useNormalLEDs", leds.useNormalLeds); v("normalLEDStartIndex", leds.normalStartIndex);
    v("ledColor1Enabled", leds.color1); v("ledColor2Enabled", leds.color2); v("ledColor3Enabled", leds.color3);
    v("ledColorDisabled", leds.colorOff);
    v("patternOffset", patternOffset); v("patternSwitchId", patternSwitchId);
}

Json::Value LightGroup::ToJSON()
{
    Json::Value value(Json::objectValue);
    value["format"] = 3;
    JsonWriter w{ value };
    Fields(w);

    Json::Value kb(Json::objectValue);
    JsonWriter kw{ kb };
    keybind.Fields(kw);
    value["keybindMenu"] = kb;

    Json::Value pts(Json::arrayValue);
    for (auto& p : points) pts.append(p->ToJSON());
    value["points"] = pts;

    Json::Value steps(Json::arrayValue);
    for (const auto& s : patternCycleSteps)
    {
        Json::Value j(Json::objectValue);
        j["pattern"] = s.pattern;
        j["duration"] = s.duration;
        j["lerpColor"] = s.lerpColor;
        steps.append(j);
    }
    value["patternCycleSteps"] = steps;
    return value;
}

// Carrega os tres formatos: v3 (este mod), mobile (offset/radius/patterns) e PC v2.x (position/size/...)
void LightGroup::FromJSON(const Json::Value& value)
{
    if (!value.isObject()) return;

    const int format = value.get("format", 0).isNumeric() ? value.get("format", 0).asInt() : 0;
    const bool mobile = format == 0 && (value.isMember("offset") || value.isMember("radius") || value["patterns"].isObject());
    const bool pc2 = format == 0 && !mobile;

    if (mobile)
    {
        // padroes da versao mobile para chaves ausentes
        distance = 1.0f; radius = 1.0f; nearClip = -0.3f; smallWhiteCoronaScale = 0.3f;
        renderPointLight = true; pointLightIntensity = 1.0f; pointLightDistance = 60.0f;
        smallWhiteCoronaTexture = 0; coronaTexture = 0; flareDistance = 100.0f;
    }

    JsonReader r{ value };
    Fields(r);

    if (value["keybindMenu"].isObject())
    {
        JsonReader kr{ value["keybindMenu"] };
        keybind.Fields(kr);
    }

    if (pc2)
    {
        r("position", offset);
        r("size", radius);
        // v2.x: tipo de corona do jogo, mesma numeracao (0..9)
        int type = 1, whiteType = 1;
        r("type", type);
        r("smallWhiteCoronaType", whiteType);
        coronaTexture = Clamp(type, 0, 9);
        smallWhiteCoronaTexture = Clamp(whiteType, 0, 9);
        int flareType = 0;
        r("flareType", flareType);
        useFlare = flareType != 0;
        flareTexture = flareType == 2 ? 2 : 1;
        r("reflect", renderPointLight);
        r("reflectionIntensity", pointLightIntensity);
        r("reflectionDistance", pointLightDistance);
        bool turnOnSiren = true;
        r("turnOnSiren", turnOnSiren);
        enableWithLights = turnOnSiren;

        const Json::Value& lb = value["lightbarSettings"];
        if (lb.isObject())
        {
            JsonReader lr{ lb };
            lr("useLightbarLeds", leds.useLightbarLeds);
            lr("object_prefix", leds.objectPrefix);
            lr("ledOnColor", leds.color1);
            leds.color2 = leds.color3 = leds.color1;
            lr("ledOffColor", leds.colorOff);
        }
    }

    points.clear();
    if (value["points"].isArray())
        for (const auto& j : value["points"])
        {
            if (points.size() >= 50) break;
            points.push_back(std::make_unique<Point>());
            points.back()->FromJSON(j);
            // no mobile "useCustomColor" tambem liga as cores de LED aceso/apagado do ponto
            if (mobile && points.back()->useCustomColor
                && (j.isMember("customLedColor_on") || j.isMember("customLedColor_off")))
                points.back()->useCustomLedColor = true;
        }

    patternCycleSteps.clear();
    if (value["patternCycleSteps"].isArray())
    {
        for (const auto& j : value["patternCycleSteps"])
        {
            if (!j.isObject()) continue;
            PatternCycleStep s;
            JsonReader sr{ j };
            sr("duration", s.duration);
            sr("lerpColor", s.lerpColor);
            if (j["pattern"].isString()) s.pattern = j["pattern"].asString();
            else if (j["pattern"].isNumeric())
            {
                const int i = j["pattern"].asInt();
                if (i >= 0 && i < (int)Patterns::list.size()) s.pattern = Patterns::list[i]->name;
            }
            // v2.x gravava sempre 7000: tratar como "tempo global"
            if (pc2 && s.duration == 7000) s.duration = 0;
            if (!s.pattern.empty()) patternCycleSteps.push_back(s);
        }
    }
    else if (value["patterns"].isObject())
    {
        // mobile: { "4_lights-1": true, ... }
        for (const auto& name : value["patterns"].getMemberNames())
        {
            bool enabled = false;
            FromJson(value["patterns"][name], enabled);
            if (enabled) patternCycleSteps.push_back({ name, 0, false });
        }
    }

    // sem lista salva: usar todos os compativeis (conforme a opcao)
    const bool hadList = value.isMember("patternCycleSteps") || (value["patterns"].isObject() && !value["patterns"].empty());
    if (!hadList && g_Settings.defaultPatternsEnabled) UseAllPatterns();

    radius = Clamp(radius, 0.0f, 20.0f);
    fadeSpeed = Clamp(fadeSpeed, 50, 5000);
    smoothLedFadeSpeed = Clamp(smoothLedFadeSpeed, 10, 5000);
    lightSlot = Clamp(lightSlot, 0, 19);
    patternSwitchId = Clamp(patternSwitchId, 1, 2);
}
