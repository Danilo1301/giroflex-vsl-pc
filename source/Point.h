#pragma once

#include "LightGroupShadow.h"
#include "LightGroupRotateObject.h"

enum class eSirenPosition { LEFT, MIDDLE, RIGHT };
enum class eSirenDirection { FRONT, BOTH, BACK, SIDES };

class Point {
public:
    std::string name = "";
    CVector position = CVector(0, 0, 0);       // deslocamento em relacao a formula do grupo
    std::string object = "";                   // objeto do modelo que muda de cor junto com o ponto
    bool hideCorona = false;
    std::string followDummy;                   // dummy que a corona acompanha; vazio = o do grupo

    bool useCustomColor = false;
    CRGBA customColor = CRGBA(255, 255, 0, 255);
    bool useCustomLedColor = false;
    CRGBA ledColorOn = CRGBA(255, 255, 255, 255);
    CRGBA ledColorOff = CRGBA(0, 0, 0, 255);
    eSirenDirection direction = eSirenDirection::BOTH;   // BOTH = segue o grupo
    eSirenPosition sirenPosition = eSirenPosition::LEFT;

    // sombras
    LightGroupShadow shadow;
    bool useCustomShadow = false;
    GroundShadow ground;

    // ponto branco central
    bool useCustomWhiteColor = false;
    CRGBA customWhiteColor = CRGBA(255, 255, 255, 255);
    int whiteCount = 1;
    float whiteScale = 1.0f;
    int whiteAxis = 0;             // 0 horizontal (X), 1 vertical (Z), 2 frontal (Y)
    float whiteDistance = 0.15f;
    float whiteRotation = 0.0f;
    float whiteRotationX = 0.0f;
    int whiteLineCount = 1;
    float whiteLineSpacing = 0.15f;
    int whiteLineInclination = 0;  // 0 nenhuma, 1 frontal, 2 lados
    float whiteLineInclinationDist = 0.0f;
    std::vector<CVector> whiteOffsets;

    LightGroupRotateObject rotateObject;

    int TotalWhite() const;
    void ApplyWhiteLayout();
    void CopyWhiteLayoutFrom(const Point& other, bool invertX = false, bool invertY = false);

    Json::Value ToJSON();
    void FromJSON(const Json::Value& value);

private:
    template <class V> void Fields(V& v);
};
