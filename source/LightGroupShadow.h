#pragma once

#include "Fields.h"

// Sombra com textura propria por ponto (sistema da versao PC, extraShadows/extra<N>.png)
struct LightGroupShadow {
    bool enabled = false;
    int textureIndex = 1;       // extraShadows/extra<N>.png
    CVector position = CVector(0, 0, 0);
    float angle = 0.0f;
    float width = 1.0f;
    float height = 1.0f;
    float intensity = 1.0f;
    bool rotate = false;
    float rotateOffsetPos = 0.0f;
    float rotateOffsetAngle = 0.0f;

    template <class V> void Fields(V& v)
    {
        v("enabled", enabled); v("textureIndex", textureIndex); v("position", position);
        v("angle", angle); v("width", width); v("height", height); v("intensity", intensity);
        v("rotate", rotate); v("rotateOffsetPos", rotateOffsetPos); v("rotateOffsetAngle", rotateOffsetAngle);
    }
};

// Sombra no chao (sistema da versao mobile, comando 016F do jogo)
struct GroundShadow {
    bool render = false;
    float intensity = 0.8f;
    float size = 5.0f;
    float positionX = 0.0f;
    float positionY = 0.0f;
    int texture = 3;
    float rotation = 0.0f;
    bool flip = false;

    template <class V> void Fields(V& v)
    {
        v("renderShadow", render); v("shadowIntensity", intensity); v("shadowSize", size);
        v("shadowPositionX", positionX); v("shadowPositionY", positionY); v("shadowTexture", texture);
        v("shadowRotation", rotation); v("shadowFlipTextures", flip);
    }
};
