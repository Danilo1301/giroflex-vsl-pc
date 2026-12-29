#include "pch.h"
#include "MobileUI.h"
#include "windows/UICommon.h"

#include "EditorState.h"
#include "Vehicles.h"
#include "menu/Menu.h"

// Tela inicial, "Giroflex", edicao de grupo e de pontos (WindowMain / WindowLightGroups / WindowEditing do mobile)
namespace Mobile {

namespace {
    const char* kTitle = "Giroflex VSL v3.9.7 (by Danilo1301)";

    std::vector<std::string> DirectionItems()
    {
        return { TRS("FRENTE", "FRONT"), TRS("PADRAO", "DEFAULT"), TRS("TRAS", "BACK"), TRS("LADOS", "SIDES") };
    }

    Screen GroupScreen(const std::string& title, LightGroup* g)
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

    void TurnOn() { if (Car()) Car()->SetLights(true); }

    // ---------------- ponto branco: padronizar / sincronizar ----------------

    void OpenStandardize(LightGroup* g)
    {
        auto marks = std::make_shared<std::vector<char>>(g->points.size(), 0);
        auto invert = std::make_shared<std::pair<bool, bool>>(false, false);

        Screen s = GroupScreen(TRS("Padronizar pontos brancos", "Standardize white points"), g);
        s.point = true;
        s.build = [g, marks, invert](Rows& r) {
            marks->resize(g->points.size(), 0);
            for (int i = 0; i < (int)g->points.size(); i++)
                r.Check(TRS("Luz ", "Light ") + std::to_string(i + 1), (*marks)[i] != 0,
                    [marks, i](bool v) { (*marks)[i] = v; });
            r.Check(TRS("Inverter X", "Invert X"), &invert->first);
            r.Check(TRS("Inverter Y", "Invert Y"), &invert->second);
            r.Button(TRS("Todas", "All"), [marks]() { std::fill(marks->begin(), marks->end(), (char)1); });
            r.Button(TRS("Aplicar nos selecionados", "Apply to selected"), CurrentStyle().secondary, [g, marks, invert]() {
                Point* p = CurrentPoint(g);
                if (!p) return;
                int n = 0;
                for (int i = 0; i < (int)g->points.size() && i < (int)marks->size(); i++)
                    if ((*marks)[i] && g->points[i].get() != p)
                    {
                        g->points[i]->CopyWhiteLayoutFrom(*p, invert->first, invert->second);
                        n++;
                    }
                TipMessage::Add(TRS("Pontos atualizados: ", "Points updated: ") + std::to_string(n));
                Pop();
            });
        };
        Push(s);
    }

    void OpenSync(LightGroup* g)
    {
        auto marks = std::make_shared<std::set<LightGroup*>>();

        Screen s = GroupScreen(TRS("Sincronizar entre grupos", "Sync across groups"), g);
        s.point = true;
        s.build = [g, marks](Rows& r) {
            auto& groups = LightGroups::Get(Car()->model);
            for (int i = 0; i < (int)groups.size(); i++)
            {
                LightGroup* other = groups[i].get();
                if (other == g) continue;
                r.Check(TRS("Grupo ", "Group ") + std::to_string(i + 1), marks->count(other) != 0, [marks, other](bool v) {
                    if (v) marks->insert(other);
                    else marks->erase(other);
                });
            }
            r.Button(TRS("Aplicar nos selecionados", "Apply to selected"), CurrentStyle().secondary, [g, marks]() {
                Point* p = CurrentPoint(g);
                if (!p) return;
                p->ApplyWhiteLayout();
                int n = 0;
                for (auto& other : LightGroups::Get(Car()->model))
                {
                    if (other.get() == g || !marks->count(other.get())) continue;
                    for (auto& point : other->points) { point->CopyWhiteLayoutFrom(*p); n++; }
                }
                TipMessage::Add(TRS("Pontos atualizados: ", "Points updated: ") + std::to_string(n));
                Pop();
            });
        };
        Push(s);
    }

    // ---------------- um ponto ----------------

    void OpenPoint(LightGroup* g, int index)
    {
        g_Editor.point = index;
        auto white = std::make_shared<int>(1);     // ponto branco selecionado

        Screen s = GroupScreen(TRS("Editar pontos", "Edit points"), g);
        s.point = true;
        s.build = [g, white](Rows& r) {
            Point* p = CurrentPoint(g);
            if (!p) return;
            const float add = MoveSpeed();
            auto layout = [p]() { p->ApplyWhiteLayout(); };
            auto colorOf = [g](CRGBA Point::* member) {
                return [g, member]() -> CRGBA* { Point* q = CurrentPoint(g); return q ? &(q->*member) : nullptr; };
            };

            r.Button(TRS("Editar posicao", "Edit position"), [g, add]() {
                PositionScreen(TRS("Editar posicao", "Edit position"), g,
                    [g]() -> CVector* { Point* q = CurrentPoint(g); return q ? &q->position : nullptr; }, add, true);
            });
            r.Check(TRS("Tirar essa corona", "Remove this corona"), &p->hideCorona);

            // como no mobile: esta caixa liga a cor propria da corona e do LED do ponto
            r.Check(TRS("Usar Cor Customizada Do Corona", "Use custom corona color"), p->useCustomColor, [p](bool v) {
                p->useCustomColor = v;
                p->useCustomLedColor = v;
            });
            r.Button(TRS("Cor", "Color"), [g, colorOf]() {
                ColorScreen(TRS("Editar cor", "Edit color"), g, colorOf(&Point::customColor), &g_Settings.presetsCorona, true);
            }).Dot(p->customColor);

            r.Check(TRS("Customizar Cor Do Ponto", "Customize point color"), &p->useCustomWhiteColor);
            r.Button(TRS("Cor Do Ponto", "Point color"), [g, colorOf]() {
                ColorScreen(TRS("Editar cor", "Edit color"), g, colorOf(&Point::customWhiteColor), &g_Settings.presetsWhite, true);
            }).Dot(p->customWhiteColor);

            r.Float(TRS("Tamanho", "Size"), &p->whiteScale, 0.0f, 3.0f, 0.005f);
            r.Int(TRS("Quantia De Pontos", "Number of points"), &p->whiteCount, 1, 100, 1, layout, false);
            r.Options(TRS("Orientacao pontos brancos", "White points orientation"), p->whiteAxis,
                { "Horizontal", "Vertical", TRS("Frontal", "Depth") }, [p](int v) { p->whiteAxis = v; p->ApplyWhiteLayout(); });
            r.Float(TRS("Distancia pontos brancos", "White points spacing"), &p->whiteDistance, 0.0f, 2.0f, add, layout);
            const float rot = std::max(0.1f, add * 1000.0f);
            r.Float(TRS("Rotacao Z (baixo)", "Rotation Z"), &p->whiteRotation, -36000.0f, 36000.0f, rot, layout);
            r.Float(TRS("Rotacao X (cima)", "Rotation X"), &p->whiteRotationX, -36000.0f, 36000.0f, rot, layout);
            r.Int(TRS("Linhas de ponto branco", "White point lines"), &p->whiteLineCount, 1, 20, 1, layout, false);
            r.Float(TRS("Espacamento entre linhas", "Line spacing"), &p->whiteLineSpacing, 0.0f, 2.0f, add, layout);
            r.Options(TRS("Inclinacao das linhas", "Line inclination"), p->whiteLineInclination,
                { TRS("Nenhuma", "None"), TRS("Frontal", "Depth"), TRS("Lados", "Sides") },
                [p](int v) { p->whiteLineInclination = v; p->ApplyWhiteLayout(); });
            r.Float(TRS("Distancia da inclinacao", "Inclination distance"), &p->whiteLineInclinationDist,
                -2.0f, 2.0f, add, layout);

            r.Button(TRS("Padronizar pontos brancos", "Standardize white points"), [g]() { OpenStandardize(g); });
            r.Button(TRS("Sincronizar entre grupos", "Sync across groups"), [g]() { OpenSync(g); });

            if ((int)p->whiteOffsets.size() != p->TotalWhite()) p->ApplyWhiteLayout();
            const int total = std::max(1, (int)p->whiteOffsets.size());
            *white = Clamp(*white, 1, total);
            r.Int(TRS("Selecionar Ponto", "Select point"), white.get(), 1, total, 1, {}, false);
            r.Button(TRS("Mover", "Move"), [g, white, add]() {
                PositionScreen(TRS("Mover", "Move"), g, [g, white]() -> CVector* {
                    Point* q = CurrentPoint(g);
                    if (!q || q->whiteOffsets.empty()) return nullptr;
                    return &q->whiteOffsets[Clamp(*white - 1, 0, (int)q->whiteOffsets.size() - 1)];
                }, add, true);
            });

            const Action ledChanged = [g]() {
                Point* q = CurrentPoint(g);
                if (q && q->useCustomColor) q->useCustomLedColor = true;
            };
            r.Button(TRS("Cor do LED (ligado)", "LED color (on)"), [g, colorOf, ledChanged]() {
                ColorScreen(TRS("Editar cor", "Edit color"), g, colorOf(&Point::ledColorOn), &g_Settings.presetsLed, true,
                    ledChanged);
            }).Dot(p->ledColorOn);
            r.Button(TRS("Cor do LED (desligado)", "LED color (off)"), [g, colorOf, ledChanged]() {
                ColorScreen(TRS("Editar cor", "Edit color"), g, colorOf(&Point::ledColorOff), &g_Settings.presetsLed, true,
                    ledChanged);
            }).Dot(p->ledColorOff);

            r.Options(TRS("Direcao das luzes", "Light direction"), (int)p->direction, DirectionItems(),
                [p](int v) { p->direction = (eSirenDirection)v; });
            r.Button(TRS("Girar", "Rotate"), [g]() { OpenPointRotate(g); });
            r.Button("Shadow", [g]() { OpenPointShadow(g); });
        };
        Push(s);
    }

    void OpenPoints(LightGroup* g)
    {
        Screen s = GroupScreen(TRS("Editar pontos", "Edit points"), g);
        s.build = [g](Rows& r) {
            for (int i = 0; i < (int)g->points.size(); i++)
            {
                const Point& p = *g->points[i];
                Row& row = r.Button(TRS("Editar ", "Edit ") + std::to_string(i + 1), kPoint, [g, i]() { OpenPoint(g, i); });
                if (p.useCustomColor) row.Dot(p.customColor);
            }
        };
        Push(s);
    }

    void OpenEditingOptions(LightGroup* g)
    {
        Screen s = GroupScreen(TRS("Opcoes de edicao", "Editing options"), g);
        s.build = [](Rows& r) {
            r.Check(TRS("Congelar luzes", "Freeze lights"), &g_Editor.freeze);
            r.Check(TRS("Mostrar apenas esta luz", "Show only this light"), &g_Editor.onlyCurrent);
            r.Float(TRS("Velocidade mover luzes", "Light move speed"), &MoveSpeedSetting(), 0.0f, 5.0f, 0.01f);
            r.Check(TRS("Modo edicao", "Edit mode"), &g_Editor.editColors);
        };
        Push(s);
    }

    // ---------------- um grupo ----------------

    void OpenGroup(LightGroup* g)
    {
        g_Editor.group = g;
        g_Editor.point = 0;

        Screen s = GroupScreen(kTitle, g);
        s.build = [g](Rows& r) {
            std::vector<std::string> amounts;
            for (int i = 0; i <= 50; i++) amounts.push_back(std::to_string(i) + TRS(" luzes", " lights"));
            r.Options(TRS("Tipo giroflex", "Light type"), (int)g->points.size(), amounts,
                [g](int v) { g->SetNumberOfPoints(v); TurnOn(); });

            r.Button(TRS("Editar pontos", "Edit points"), [g]() { OpenPoints(g); });
            r.Float(TRS("Tamanho", "Size"), &g->radius, 0.0f, 5.0f, 0.01f);
            r.Button(TRS("Editar posicao", "Edit position"), [g]() {
                const float add = MoveSpeed();
                PositionScreen(TRS("Editar posicao", "Edit position"), g, [g]() -> CVector* { return &g->offset; }, add,
                    false, [g, add](Rows& rows) {
                        rows.Float(TRS("Distancia", "Distance"), &g->distance, -10.0f, 10.0f, add);
                        rows.Float(TRS("Curva", "Curve"), &g->curve, -1.0f, 1.0f, 0.0005f, {}, 1000.0f);
                    });
            });
            r.Button(TRS("Opcoes de edicao", "Editing options"), [g]() { OpenEditingOptions(g); });
            r.Button(TRS("Luz branca por dentro", "White light inside"), [g]() { OpenWhiteCorona(g); });
            r.Button("LEDs", [g]() { OpenLeds(g); });
            r.Button("Patterns", [g]() { OpenPatterns(g); });
            r.Int("Pattern offset", &g->patternOffset, 0, 30, 1, {}, false);
            r.Options(TRS("Direcao das luzes", "Light direction"), (int)g->direction, DirectionItems(),
                [g](int v) { g->direction = (eSirenDirection)v; });
            r.Float("Near clip", &g->nearClip, 0.0f, 5.0f, 0.01f);
            r.Options("Corona texture", WindowCorona::TextureToIndex(g->coronaTexture, g->coronaTextureName), WindowCorona::TextureNames(),
                [g](int v) { WindowCorona::SetTexture(v, g->coronaTexture, g->coronaTextureName); });
            r.Int(TRS("Painel slot ID", "Panel slot ID"), &g->lightSlot, 0, 19, 1, {}, false);
            r.Int(TRS("Id trocar padroes", "Pattern switch ID"), &g->patternSwitchId, 1, 2, 1, {}, false);
            r.Button("Shadow", [g]() { OpenShadow(g); });
            r.Button(TRS("Reflexo", "Reflection"), [g]() { OpenReflection(g); });

            CRGBA* colors[] = { &g->color1, &g->color2, &g->color3 };
            for (int i = 0; i < 3; i++)
            {
                CRGBA* color = colors[i];
                const std::string name = TRS("Cor ", "Color ") + std::to_string(i + 1);
                r.Button(name, [g, color, name]() {
                    ColorScreen(name, g, [color]() { return color; }, &g_Settings.presetsCorona, false);
                }).Dot(*color);
            }

            r.Button("Flare", [g]() { OpenFlare(g); });
            r.Button(TRS("Girar", "Rotate"), [g]() { OpenRotate(g); });
            r.Check(TRS("Luzes sempre acesas", "Lights always on"), &g->alwaysEnabled);
            r.Check(TRS("Congelar luzes", "Freeze lights"), &g->freezeLights);
            r.Check(TRS("Ativar com as luzes", "Enable with lights"), &g->enableWithLights);
            r.Check(TRS("Ativar Fade", "Enable fade"), &g->fade);
            r.Int(TRS("Velocidade Fade", "Fade speed"), &g->fadeSpeed, 50, 2000, 10);
            r.Check(TRS("Luzes Suaves", "Smooth lights"), &g->smoothLedFade);
            r.Int(TRS("Velocidade Da Suavizacao", "Smoothing speed"), &g->smoothLedFadeSpeed, 50, 2000, 10);

            r.Button(TRS("Duplicar", "Duplicate"), [g]() {
                Confirm(TRS("Duplicar luzes?", "Duplicate lights?"), [g]() {
                    if (!Car()) return;
                    auto& groups = LightGroups::Get(Car()->model);
                    for (int i = 0; i < (int)groups.size(); i++)
                        if (groups[i].get() == g)
                        {
                            LightGroups::Duplicate(Car()->model, i);
                            TurnOn();
                            Home();
                            return;
                        }
                });
            });
            r.Button(TRS("Deletar", "Delete"), kRed, [g]() {
                Confirm(TRS("Remover?", "Remove?"), [g]() {
                    if (!Car()) return;
                    auto& groups = LightGroups::Get(Car()->model);
                    for (int i = 0; i < (int)groups.size(); i++)
                        if (groups[i].get() == g)
                        {
                            Vehicles::Forget(g);
                            LightGroups::Remove(Car()->model, i);
                            g_Editor.group = nullptr;
                            Home();
                            return;
                        }
                });
            });
        };
        Push(s);
    }
}

Screen GroupsScreen()
{
    Screen s;
    s.title = kTitle;
    s.build = [](Rows& r) {
        if (!Car()) return;
        const int model = Car()->model;
        const int count = LightGroups::Has(model) ? (int)LightGroups::Get(model).size() : 0;
        r.Text(TRS("Quantidade: ", "Amount: ") + std::to_string(count));
        r.Button(TRS("Adicionar", "Add"), [model]() {
            LightGroups::Add(model);
            TurnOn();
        });
        if (!count) return;
        auto& groups = LightGroups::Get(model);
        for (int i = 0; i < (int)groups.size(); i++)
        {
            LightGroup* g = groups[i].get();
            r.Button(TRS("Editar ", "Edit ") + std::to_string(i + 1), CurrentStyle().secondary, [g]() { OpenGroup(g); })
                .Dot(g->color3).Dot(g->color2).Dot(g->color1);
        }
    };
    return s;
}

Screen MainScreen()
{
    Screen s;
    s.title = kTitle;
    s.perPage = 8;
    s.build = [](Rows& r) {
        if (Car())
        {
            r.Text(TRS("Veiculo ID ", "Vehicle ID ") + std::to_string(Car()->model));
            r.Button("Giroflex", []() { Push(GroupsScreen()); });
        }
        else r.Text(TRS("Voce precisa estar em um veiculo", "You need to be in a vehicle"));
        r.Button(TRS("Opcoes", "Options"), []() { Push(SettingsScreen()); });
        r.Button(TRS("Painel superior (luzes)", "Top panel (lights)"), []() { Push(PanelScreen()); });
        r.Button(TRS("Menu do PC", "PC menu"), CurrentStyle().secondary, []() { g_Settings.mobileMenu = false; });
        r.Button(TRS("Fechar", "Close"), kRed, []() { Menu::SetOpen(false); });
    };
    return s;
}

}
