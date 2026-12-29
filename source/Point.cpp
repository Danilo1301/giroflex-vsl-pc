#include "pch.h"
#include "Point.h"

template <class V> void Point::Fields(V& v)
{
    v("name", name); v("customOffset", position); v("object", object); v("hideCorona", hideCorona);
    v("followDummy", followDummy);
    v("useCustomColor", useCustomColor); v("customColor", customColor);
    v("useCustomLedColor", useCustomLedColor); v("customLedColor_on", ledColorOn); v("customLedColor_off", ledColorOff);
    v.Enum("customDirection", direction, 3); v.Enum("sirenPosition", sirenPosition, 2);
    v("useCustomShadow", useCustomShadow);
    ground.Fields(v);
    v("useCustomWhiteCoronaColor", useCustomWhiteColor); v("customWhiteCoronaColor", customWhiteColor);
    v("whiteCoronaCount", whiteCount); v("whiteCoronaScale", whiteScale); v("whiteAxis", whiteAxis);
    v("whiteDistance", whiteDistance); v("whiteRotation", whiteRotation); v("whiteRotationX", whiteRotationX);
    v("whiteLineCount", whiteLineCount); v("whiteLineSpacing", whiteLineSpacing);
    v("whiteLineInclination", whiteLineInclination); v("whiteLineInclinationDist", whiteLineInclinationDist);
}

int Point::TotalWhite() const
{
    return Clamp(whiteCount, 1, 100) * Clamp(whiteLineCount, 1, 20);
}

// Distribui os pontos brancos em linhas/colunas, com inclinacao e rotacao
void Point::ApplyWhiteLayout()
{
    whiteCount = Clamp(whiteCount, 1, 100);
    whiteLineCount = Clamp(whiteLineCount, 1, 20);
    const int n = whiteCount, lines = whiteLineCount;
    const float half = whiteDistance * 0.5f * (n - 1);
    const float halfLines = whiteLineSpacing * 0.5f * (lines - 1);
    const float rz = whiteRotation * PI_F / 180.0f;
    const float rx = whiteRotationX * PI_F / 180.0f;

    whiteOffsets.clear();
    whiteOffsets.reserve((size_t)n * lines);

    for (int line = 0; line < lines; line++)
    {
        const float lineOff = lines > 1 ? line * whiteLineSpacing - halfLines : 0.0f;
        for (int i = 0; i < n; i++)
        {
            const float along = n > 1 ? i * whiteDistance - half : 0.0f;
            CVector p(0, 0, 0);
            // eixo principal + eixo das linhas
            if (whiteAxis == 1)      { p.z = along; p.x = lineOff; }
            else if (whiteAxis == 2) { p.y = along; p.x = lineOff; }
            else                     { p.x = along; p.z = lineOff; }

            if (whiteLineInclination != 0 && lines > 1)
            {
                const float t = (float)line / (float)(lines - 1) - 0.5f;
                if (whiteLineInclination == 1) p.y += t * whiteLineInclinationDist;
                else p.x += t * whiteLineInclinationDist;
            }

            if (rz != 0.0f)
            {
                const float x = p.x, y = p.y;
                p.x = x * std::cos(rz) - y * std::sin(rz);
                p.y = x * std::sin(rz) + y * std::cos(rz);
            }
            if (rx != 0.0f)
            {
                const float y = p.y, z = p.z;
                p.y = y * std::cos(rx) - z * std::sin(rx);
                p.z = y * std::sin(rx) + z * std::cos(rx);
            }
            whiteOffsets.push_back(p);
        }
    }
}

void Point::CopyWhiteLayoutFrom(const Point& o, bool invertX, bool invertY)
{
    whiteCount = o.whiteCount; whiteScale = o.whiteScale; whiteAxis = o.whiteAxis;
    whiteDistance = o.whiteDistance; whiteRotation = o.whiteRotation; whiteRotationX = o.whiteRotationX;
    whiteLineCount = o.whiteLineCount; whiteLineSpacing = o.whiteLineSpacing;
    whiteLineInclination = o.whiteLineInclination; whiteLineInclinationDist = o.whiteLineInclinationDist;
    whiteOffsets = o.whiteOffsets;
    for (auto& p : whiteOffsets)
    {
        if (invertX) p.x = -p.x;
        if (invertY) p.y = -p.y;
    }
}

Json::Value Point::ToJSON()
{
    Json::Value value(Json::objectValue);
    JsonWriter w{ value };
    Fields(w);

    Json::Value offsets(Json::arrayValue);
    for (const auto& p : whiteOffsets) offsets.append(ToJson(p));
    value["whiteCoronaOffsets"] = offsets;

    Json::Value rot(Json::objectValue);
    JsonWriter rw{ rot };
    rotateObject.Fields(rw);
    value["rotateObject"] = rot;

    if (shadow.enabled)
    {
        Json::Value sh(Json::objectValue);
        JsonWriter sw{ sh };
        shadow.Fields(sw);
        value["shadow"] = sh;
    }
    return value;
}

void Point::FromJSON(const Json::Value& value)
{
    if (!value.isObject()) return;
    JsonReader r{ value };
    Fields(r);

    // ---- chaves da versao PC 2.x ----
    r("position", position);
    if (value.isMember("useCustomEnabledColor")) r("useCustomEnabledColor", useCustomLedColor);
    r("enabledColor", ledColorOn);
    r("disabledColor", ledColorOff);

    whiteOffsets.clear();
    if (value["whiteCoronaOffsets"].isArray())
        for (const auto& j : value["whiteCoronaOffsets"])
        {
            CVector p(0, 0, 0);
            FromJson(j, p);
            whiteOffsets.push_back(p);
        }
    whiteCount = Clamp(whiteCount, 1, 100);
    whiteLineCount = Clamp(whiteLineCount, 1, 20);
    if ((int)whiteOffsets.size() != TotalWhite()) ApplyWhiteLayout();

    if (value["rotateObject"].isObject())
    {
        JsonReader rr{ value["rotateObject"] };
        rotateObject.Fields(rr);
        // v2.x girava o proprio "object" do ponto
        if (!value["rotateObject"].isMember("object"))
        {
            if (rotateObject.rotate) rotateObject.object = object;
            rotateObject.rotate = !rotateObject.object.empty() && rotateObject.rotate;
        }
        if (rotateObject.object == "[none]") rotateObject.object.clear();
    }

    if (value["shadow"].isObject())
    {
        JsonReader sr{ value["shadow"] };
        shadow.Fields(sr);
    }
}
