#pragma once

#include "Point.h"
#include "PatternCycleStep.h"
#include "Patterns.h"

enum class eCoronaGroupFlare { NONE, SUN, HEADLIGHTS };

struct LightbarSettings {
    bool useLightbarLeds = false;          // LEDs 3D "lightbar-led-N"
    int lightbarStartIndex = 1;
    std::string objectPrefix = "lightbar-led-";
    bool useNormalLeds = false;            // LEDs 3D "led-N"
    int normalStartIndex = 1;
    CRGBA color1 = CRGBA(255, 255, 255, 255);
    CRGBA color2 = CRGBA(255, 255, 255, 255);
    CRGBA color3 = CRGBA(255, 255, 255, 255);
    CRGBA colorOff = CRGBA(30, 0, 0, 255);

    bool Any() const { return useLightbarLeds || useNormalLeds; }
};

// teclas do painel do grupo (formato do JSON da v2.x)
struct GroupKeybind {
    int key = 'Z';
    bool ctrl = true, alt = false, shift = false;

    int Mods() const { return (ctrl ? 1 : 0) | (shift ? 2 : 0) | (alt ? 4 : 0); }

    template <class V> void Fields(V& v) { v("key", key); v("ctrl", ctrl); v("alt", alt); v("shift", shift); }
};

class LightGroup {
public:
    std::string name = "Light group";
    std::string sourceFile;          // usado para preservar o nome do arquivo

    CVector offset = CVector(0, 0, 0);
    std::vector<std::unique_ptr<Point>> points;
    bool pointsPositionFixed = false;
    bool isPositionLightGroup = false;
    std::string followDummy;         // dummy que os pontos acompanham; vazio = presos ao veiculo
    float distance = 0.3f;
    float curve = 0.0f;
    eSirenDirection direction = eSirenDirection::BOTH;

    // cores (esquerda / direita / meio)
    CRGBA color1 = CRGBA(255, 0, 0, 255);
    CRGBA color2 = CRGBA(0, 0, 255, 255);
    CRGBA color3 = CRGBA(255, 255, 255, 255);

    // corona
    float radius = 0.2f;
    int coronaTexture = 1;           // eCoronaType (0..9)
    std::string coronaTextureName;   // PNG de data/lights/extras; vazio = usa o coronaTexture
    float nearClip = 0.3f;
    int lightSlot = 0;               // AUX (0 = slot 1)
    bool alwaysEnabled = false;
    bool enableWithLights = true;
    bool freezeLights = false;

    // ponto branco central
    bool useSmallWhiteCorona = true;
    float smallWhiteCoronaScale = 0.4f;
    int smallWhiteCoronaTexture = 1;
    std::string smallWhiteCoronaTextureName;
    CRGBA smallWhiteCoronaColor = CRGBA(255, 255, 255, 255);

    // flare
    bool useFlare = false;
    float flareIntensity = 1.0f;
    float flareDistance = 150.0f;
    int flareTexture = 1;

    // sombra no chao (016F)
    GroundShadow ground;
    int shadowEdgePair = 0;

    // reflexo / luz
    bool renderPointLight = false;
    float pointLightIntensity = 0.5f;
    float pointLightDistance = 50.0f;
    bool realisticReflection = false;
    float reflIntensity = 1.0f;
    float reflDistance = 60.0f;
    CVector reflOffset = CVector(0, 0, 0);
    float reflScaleX = 1.0f, reflScaleY = 1.0f;
    int reflDir1 = 0, reflDir2 = 0;
    float reflMinDistance = 200.0f;  // 200 = 2.0 m
    bool illuminateOwn = false;
    float illuminateOwnIntensity = 0.2f;

    // efeitos
    bool fade = false;
    int fadeSpeed = 500;
    bool smoothLedFade = false;
    int smoothLedFadeSpeed = 200;
    bool rotate = false;
    float rotateDistance = 0.5f;
    float rotateSpeed = 10.0f;
    bool rotateInverse = false;

    LightbarSettings leds;
    GroupKeybind keybind;

    // patterns
    int patternOffset = 0;
    int patternSwitchId = 1;
    std::vector<PatternCycleStep> patternCycleSteps;   // lista ativa, na ordem

    Point* AddPoint();
    void SetNumberOfPoints(int amount);
    int PatternSize() const;                           // tamanho "data" compativel

    bool HasPattern(const std::string& pattern) const;
    void SetPattern(const std::string& pattern, bool enabled);
    void RemovePatternSteps() { patternCycleSteps.clear(); }
    void UseAllPatterns();                             // todos os compativeis
    void RemoveIncompatiblePatterns();

    CVector PointOffset(int i) const;                  // posicao local do ponto (sem rotacao)

    Json::Value ToJSON();
    void FromJSON(const Json::Value& value);

private:
    template <class V> void Fields(V& v);
};
