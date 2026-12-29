#include "pch.h"
#include "MobileUI.h"
#include "windows/UICommon.h"
#include "Textures.h"

#include "EditorState.h"
#include "Vehicles.h"

// Luz branca, LEDs, Patterns, Shadow, Reflexo, Flare e Girar (mesmas telas do mobile)
namespace Mobile {

namespace {
    int shadowSensitivity = 100;

    Screen Effect(const std::string& title, LightGroup* g)
    {
        Screen s;
        s.title = title;
        s.group = g;
        return s;
    }

    Point* CurrentPoint(LightGroup* g)
    {
        if (g->points.empty()) return nullptr;
        return g->points[Clamp(g_Editor.point, 0, (int)g->points.size() - 1)].get();
    }

    void ColorButton(Rows& r, const std::string& name, LightGroup* g, CRGBA* color, std::vector<CRGBA>* presets)
    {
        r.Button(name, [g, color, presets, name]() {
            ColorScreen(name, g, [color]() { return color; }, presets, false);
        }).Dot(*color);
    }

    // campos comuns da sombra no chao (grupo e ponto)
    void ShadowRows(Rows& r, GroundShadow& s)
    {
        const float step = 0.01f * shadowSensitivity / 100.0f;
        r.Float(TRS("Shadow - intensidade", "Shadow - intensity"), &s.intensity, 0.0f, 2.0f, 0.01f);
        r.Float(TRS("Shadow - tamanho", "Shadow - size"), &s.size, 0.0f, 100.0f, step);
        r.Float("X", &s.positionX, -100.0f, 100.0f, step);
        r.Float("Y", &s.positionY, -100.0f, 100.0f, step);
        r.Int(TRS("Sensibilidade Shadows", "Shadow sensitivity"), &shadowSensitivity, 100, 1000, 10);
        r.Float(TRS("Rotacao", "Rotation"), &s.rotation, -1000.0f, 1000.0f, 0.01f);
        r.Check(TRS("Inverter shadows", "Flip shadows"), &s.flip);
        r.Int(TRS("Textura", "Texture"), &s.texture, 1, Textures::LastShadow(), 1, {}, false);
    }

    std::vector<std::string> ReflectionItems(bool second)
    {
        std::vector<std::string> out;
        if (second) out.push_back("OFF");
        for (const std::string& item : { TRS("PADRAO", "DEFAULT"), TRS("FRENTE", "FRONT"), TRS("TRAS", "BACK"),
            TRS("LADOS", "SIDES"), std::string("F + S"), std::string("R + S") })
            out.push_back(item);
        return out;
    }

    void OpenPatternList(LightGroup* g)
    {
        Screen s = Effect("Select patterns", g);
        s.build = [g](Rows& r) {
            for (Pattern* pattern : Patterns::Compatible(g->PatternSize()))
            {
                const std::string name = pattern->name;
                r.Check(name, g->HasPattern(name), [g, name](bool v) { g->SetPattern(name, v); });
            }
        };
        Push(s);
    }

    void OpenObjectList(LightGroup* g)
    {
        Screen s = Effect("Select object", g);
        s.point = true;
        s.perPage = 8;
        s.build = [g](Rows& r) {
            Point* p = CurrentPoint(g);
            if (!p || !Car()) return;
            r.Button("[none]", [p]() { p->rotateObject.object.clear(); Pop(); });
            for (const std::string& name : Car()->FrameNames())
                r.Button(name, [p, name]() {
                    p->rotateObject.object = name;
                    p->rotateObject.rotate = true;
                    Pop();
                });
        };
        Push(s);
    }
}

void OpenWhiteCorona(LightGroup* g)
{
    Screen s = Effect(TRS("Luz branca por dentro", "White light inside"), g);
    s.build = [g](Rows& r) {
        r.Check(TRS("Luz branca por dentro", "White light inside"), &g->useSmallWhiteCorona);
        r.Float(TRS("Tamanho", "Size"), &g->smallWhiteCoronaScale, 0.0f, 3.0f, 0.005f);
        r.Options(TRS("Textura", "Texture"), WindowCorona::TextureToIndex(g->smallWhiteCoronaTexture, g->smallWhiteCoronaTextureName), WindowCorona::TextureNames(),
                [g](int v) { WindowCorona::SetTexture(v, g->smallWhiteCoronaTexture, g->smallWhiteCoronaTextureName); });
        ColorButton(r, TRS("Cor", "Color"), g, &g->smallWhiteCoronaColor, &g_Settings.presetsWhite);
    };
    Push(s);
}

void OpenLeds(LightGroup* g)
{
    Screen s = Effect("LEDs", g);
    s.build = [g](Rows& r) {
        r.Check(TRS("Ativar LEDs giroflex", "Enable lightbar LEDs"), &g->leds.useLightbarLeds);
        r.Int("Lightbar-LED - ID", &g->leds.lightbarStartIndex, 1, 10000, 1, {}, false);
        r.Check(TRS("Ativar LEDs normais", "Enable normal LEDs"), &g->leds.useNormalLeds);
        r.Int(TRS("LED normal - ID", "Normal LED - ID"), &g->leds.normalStartIndex, 1, 10000, 1, {}, false);
        r.Button(TRS("Editar cor", "Edit color"), [g]() {
            Screen colors = Effect("LEDs", g);
            colors.build = [g](Rows& rows) {
                ColorButton(rows, TRS("Cor 1", "Color 1"), g, &g->leds.color1, &g_Settings.presetsLed);
                ColorButton(rows, TRS("Cor 2", "Color 2"), g, &g->leds.color2, &g_Settings.presetsLed);
                ColorButton(rows, TRS("Cor 3", "Color 3"), g, &g->leds.color3, &g_Settings.presetsLed);
                ColorButton(rows, TRS("Cor (desligado)", "Color (off)"), g, &g->leds.colorOff, &g_Settings.presetsLed);
            };
            Push(colors);
        });
    };
    Push(s);
}

void OpenPatterns(LightGroup* g)
{
    Screen s = Effect("Patterns", g);
    s.build = [g](Rows& r) {
        r.Button("> Select patterns", [g]() { OpenPatternList(g); });
        r.Text("Selected patterns: " + std::to_string(g->patternCycleSteps.size()) + " / "
            + std::to_string(Patterns::Compatible(g->PatternSize()).size()));
        r.Button(TRS("Desmarcar Todos Patterns", "Unselect all patterns"), kRed, [g]() { g->RemovePatternSteps(); });
        r.Button("> Close", kRed, []() { Pop(); });
    };
    Push(s);
}

void OpenShadow(LightGroup* g)
{
    Screen s = Effect("Shadow", g);
    s.build = [g](Rows& r) {
        r.Check("Shadow", &g->ground.render);
        r.Int(TRS("Shadow - pontas (0 = todos)", "Shadow - ends (0 = all)"), &g->shadowEdgePair, 0, 50, 1, {}, false);
        ShadowRows(r, g->ground);
    };
    Push(s);
}

void OpenPointShadow(LightGroup* g)
{
    Screen s = Effect("Shadow", g);
    s.point = true;
    s.build = [g](Rows& r) {
        Point* p = CurrentPoint(g);
        if (!p) return;
        r.Check("Shadow", p->useCustomShadow, [g, p](bool v) {
            // comeca com os ajustes do grupo para nao sumir a sombra ao marcar
            if (v && !p->ground.render) { p->ground = g->ground; p->ground.render = true; }
            p->useCustomShadow = v;
        });
        ShadowRows(r, p->ground);
    };
    Push(s);
}

void OpenReflection(LightGroup* g)
{
    Screen s = Effect(TRS("Reflexo", "Reflection"), g);
    s.build = [g](Rows& r) {
        r.Check(TRS("Reflexo", "Reflection"), &g->renderPointLight);
        r.Float(TRS("Reflexo - distancia", "Reflection - distance"), &g->pointLightDistance, 0.0f, 100.0f, 0.2f);
        r.Float(TRS("Reflexo - intensidade", "Reflection - intensity"), &g->pointLightIntensity, 0.0f, 1.0f, 0.01f);
        r.Check(TRS("Reflexos Realista", "Realistic reflections"), &g->realisticReflection);
        r.Int(TRS("Intensidade Real", "Real intensity"), (int)(g->reflIntensity * 100.0f + 0.5f), 1, 500, 1,
            [g](int v) { g->reflIntensity = v / 100.0f; });
        r.Float(TRS("Distancia Real", "Real distance"), &g->reflDistance, 0.0f, 100.0f, 0.2f);
        const float add = std::max(0.001f, MoveSpeed());
        r.Float(TRS("Reflexo real X", "Real reflection X"), &g->reflOffset.x, -10.0f, 10.0f, add);
        r.Float(TRS("Reflexo real Y", "Real reflection Y"), &g->reflOffset.y, -10.0f, 10.0f, add);
        r.Float(TRS("Reflexo real Z", "Real reflection Z"), &g->reflOffset.z, -10.0f, 10.0f, add);
        r.Float(TRS("Reflexo real escala X", "Real reflection scale X"), &g->reflScaleX, 0.1f, 5.0f, 0.02f);
        r.Float(TRS("Reflexo real escala Y", "Real reflection scale Y"), &g->reflScaleY, 0.1f, 5.0f, 0.02f);
        r.Options(TRS("Direcao", "Direction"), g->reflDir1, ReflectionItems(false), [g](int v) { g->reflDir1 = v; });
        r.Options(TRS("Direcao 2", "Direction 2"), g->reflDir2, ReflectionItems(true), [g](int v) { g->reflDir2 = v; });
        r.Float(TRS("Distancia para reflexo", "Distance for reflection"), &g->reflMinDistance, 0.5f, 600.0f, 0.5f);
        r.Check(TRS("Iluminar viatura", "Light up own vehicle"), &g->illuminateOwn);
        r.Float(TRS("Intensidade viatura", "Vehicle intensity"), &g->illuminateOwnIntensity, 0.0f, 1.0f, 0.01f);
    };
    Push(s);
}

void OpenFlare(LightGroup* g)
{
    Screen s = Effect("Flare", g);
    s.build = [g](Rows& r) {
        r.Check("Flare", &g->useFlare);
        r.Float(TRS("Flare - distancia", "Flare - distance"), &g->flareDistance, 10.0f, 1000.0f, 0.2f);
        r.Float(TRS("Flare - intensidade", "Flare - intensity"), &g->flareIntensity, 0.0f, 1.0f, 0.01f);
        r.Int(TRS("Textura", "Texture"), &g->flareTexture, 1, 2, 1, {}, false);
    };
    Push(s);
}

void OpenRotate(LightGroup* g)
{
    Screen s = Effect(TRS("Girar", "Rotate"), g);
    s.build = [g](Rows& r) {
        r.Check(TRS("Girar", "Rotate"), &g->rotate);
        r.Float(TRS("Distancia", "Distance"), &g->rotateDistance, 0.0f, 1000.0f, 0.01f);
        r.Float(TRS("Velocidade", "Speed"), &g->rotateSpeed, 0.0f, 50.0f, 0.1f);
        r.Check(TRS("Inverter rotacao", "Reverse rotation"), &g->rotateInverse);
    };
    Push(s);
}

void OpenPointRotate(LightGroup* g)
{
    Screen s = Effect("Point - Rotate", g);
    s.point = true;
    s.perPage = 9;                 // no mobile essa janela mostra tudo de uma vez
    s.build = [g](Rows& r) {
        Point* p = CurrentPoint(g);
        if (!p) return;
        LightGroupRotateObject& o = p->rotateObject;
        r.Button("> Select object: " + (o.object.empty() ? std::string("[none]") : o.object), [g]() { OpenObjectList(g); });
        r.Float("Speed", &o.speed, -100.0f, 100.0f, 0.5f, {}, 1.0f, 1);
        r.Options("Axis", (int)o.axis, { "X", "Y", "Z" }, [p](int v) { p->rotateObject.axis = (eRotateObjectAxis)v; });
        r.Check("Rotate always", &o.rotateAlways);
        r.Check("Show direction", &g_Editor.showDirection);
        r.Float("Direction fix", &o.directionFix, -3.14f, 3.14f, 0.1f, {}, 1.0f, 2);
        r.Options("Rotation mode", (int)o.mode, { "Continuous", "Oscillate" },
            [p](int v) { p->rotateObject.mode = (eRotateMode)v; });
        r.Button("> Close", kRed, []() { Pop(); });
    };
    Push(s);
}

}
