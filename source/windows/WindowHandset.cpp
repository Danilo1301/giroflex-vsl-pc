#include "pch.h"
#include "windows/UICommon.h"

#include "Config.h"
#include "Vehicles.h"
#include "menu/Menu.h"
#include "imgui_internal.h"

// Controlador em formato de radio de mao, igual ao do mobile (GiroflexPanelSystem).
// Tudo e desenhado na hora; as coordenadas abaixo sao as do desenho de referencia (1000 x 1255).
namespace {
    constexpr float DESIGN_W = 1000.0f, DESIGN_H = 1255.0f;
    constexpr float ORIGIN_X = 25.0f;   // canto esquerdo do desenho

    struct Canvas {
        ImDrawList* draw;
        ImGuiWindow* window;
        ImVec2 base;
        float k;

        ImVec2 P(float x, float y) const { return ImVec2(base.x + (x - ORIGIN_X) * k, base.y + y * k); }
    };

    // poligono (sentido horario) com os cantos arredondados
    void Fill(const Canvas& c, const ImVec2* pts, int count, float radius, ImU32 color)
    {
        for (int i = 0; i < count; i++)
        {
            const ImVec2 v = pts[i], a = pts[(i + count - 1) % count], b = pts[(i + 1) % count];
            auto toward = [&](const ImVec2& to) {
                const float dx = to.x - v.x, dy = to.y - v.y;
                const float len = std::max(1.0f, std::sqrt(dx * dx + dy * dy));
                const float r = std::min(radius, len * 0.45f);
                return ImVec2(v.x + dx / len * r, v.y + dy / len * r);
            };
            const ImVec2 in = toward(a), out = toward(b);
            c.draw->PathLineTo(c.P(in.x, in.y));
            c.draw->PathBezierQuadraticCurveTo(c.P(v.x, v.y), c.P(out.x, out.y), 8);
        }
        c.draw->PathFillConcave(color);
    }

    bool Inside(const Canvas& c, const ImVec2* pts, int count, const ImVec2& mouse)
    {
        bool inside = false;
        for (int i = 0, j = count - 1; i < count; j = i++)
        {
            const ImVec2 a = c.P(pts[i].x, pts[i].y), b = c.P(pts[j].x, pts[j].y);
            if ((a.y > mouse.y) != (b.y > mouse.y)
                && mouse.x < (b.x - a.x) * (mouse.y - a.y) / (b.y - a.y) + a.x)
                inside = !inside;
        }
        return inside;
    }

    struct Press { bool clicked = false, held = false, hovered = false; };

    // so o formato do botao recebe o clique: o resto do radio serve para arrastar
    Press Hit(const Canvas& c, const char* name, const ImVec2* pts, int count)
    {
        Press p;
        const ImGuiID id = c.window->GetID(name);
        if (ImGui::GetActiveID() != id && !Inside(c, pts, count, ImGui::GetIO().MousePos)) return p;

        ImRect box(c.P(pts[0].x, pts[0].y), c.P(pts[0].x, pts[0].y));
        for (int i = 1; i < count; i++) box.Add(c.P(pts[i].x, pts[i].y));
        if (!ImGui::ItemAdd(box, id)) return p;
        p.clicked = ImGui::ButtonBehavior(box, id, &p.hovered, &p.held);
        return p;
    }

    ImU32 Shade(ImU32 color, float f)
    {
        ImVec4 v = ImGui::ColorConvertU32ToFloat4(color);
        v.x = Clamp(v.x * f, 0.0f, 1.0f);
        v.y = Clamp(v.y * f, 0.0f, 1.0f);
        v.z = Clamp(v.z * f, 0.0f, 1.0f);
        return ImGui::ColorConvertFloat4ToU32(v);
    }

    // texto centralizado; encolhe se nao couber na largura
    void Label(const Canvas& c, float x, float y, float width, float size, const char* text, ImU32 color)
    {
        ImFont* font = Menu::big ? Menu::big : ImGui::GetFont();   // a maior: continua nitida aumentado
        float px = size * 1.18f * c.k;   // letras do tamanho das do controle do mobile
        ImVec2 extent = font->CalcTextSizeA(px, 10000.0f, 0.0f, text);
        if (extent.x > width * c.k)
        {
            px *= width * c.k / extent.x;
            extent = font->CalcTextSizeA(px, 10000.0f, 0.0f, text);
        }
        const ImVec2 p = c.P(x, y);
        c.draw->AddText(font, px, ImVec2(p.x - extent.x * 0.5f, p.y - extent.y * 0.5f), color, text);
    }

    // botao do radio: corpo, clique e cor conforme o estado
    Press Key(const Canvas& c, const char* name, const ImVec2* pts, int count, ImU32 color)
    {
        const Press p = Hit(c, name, pts, count);
        ImVec2 shadow[16];   // o maior botao (abordagem) tem 12 pontos
        for (int i = 0; i < count; i++) shadow[i] = ImVec2(pts[i].x, pts[i].y + 7.0f);
        Fill(c, shadow, count, 20.0f, IM_COL32(8, 9, 11, 190));
        Fill(c, pts, count, 20.0f, Shade(color, p.held ? 0.62f : p.hovered ? 1.13f : 1.0f));
        return p;
    }

    // ligado = branco; com "botoes ativos piscam" alterna entre dois tons
    ImU32 StateColor(bool on, ImU32 idle, ImU32 active, ImU32 strobe)
    {
        if (!on) return idle;
        if (!g_Settings.controllerStrobe) return active;
        const unsigned period = (unsigned)Clamp(g_Settings.controllerStrobeMs, 10, 500);
        return (GetTickCount() / period) % 2 ? strobe : active;
    }

    void Arrow(const Canvas& c, float x, float y, float dir, ImU32 color)
    {
        // dir = -1 aponta para a esquerda, +1 para a direita
        c.draw->AddTriangleFilled(c.P(x + dir * 46, y), c.P(x, y - dir * 32), c.P(x, y + dir * 32), color);
        const float bars[3][2] = { { 0, 15 }, { 20, 7 }, { 32, 5 } };
        for (const auto& bar : bars)
        {
            const float x0 = x - dir * bar[0], x1 = x - dir * (bar[0] + bar[1]);
            c.draw->AddRectFilled(c.P(std::min(x0, x1), y - 13), c.P(std::max(x0, x1), y + 13), color);
        }
        c.draw->AddRectFilled(c.P(x - dir * 34 - 12, y + 50), c.P(x - dir * 34 + 12, y + 57), color);
    }

    void LightbarIcon(const Canvas& c, ImU32 color)
    {
        c.draw->AddRect(c.P(300, 209), c.P(456, 245), color, 15 * c.k, 0, std::max(1.0f, 5 * c.k));
        for (int i = 0; i < 4; i++)
            c.draw->AddRectFilled(c.P(326.0f + i * 27, 218), c.P(347.0f + i * 27, 236), color, 3 * c.k);
        c.draw->AddCircleFilled(c.P(318, 249), 8 * c.k, color);
        c.draw->AddCircleFilled(c.P(438, 249), 8 * c.k, color);
    }

    // cadeado: fechado = controle fixado, aberto = pode arrastar
    void Padlock(const Canvas& c, float x, float y, bool closed, ImU32 color)
    {
        const float top = closed ? y - 9 : y - 15;   // centro do arco
        c.draw->PathLineTo(c.P(x - 10, y));
        c.draw->PathArcTo(c.P(x, top), 10 * c.k, IM_PI, IM_PI * 2.0f, 16);
        c.draw->PathLineTo(c.P(x + 10, closed ? y : top + 5));
        c.draw->PathStroke(color, 0, std::max(1.0f, 6 * c.k));
        c.draw->AddRectFilled(c.P(x - 19, y - 2), c.P(x + 19, y + 24), color, 6 * c.k);
    }

    // muda o tamanho sem tirar o botao de baixo do mouse (a janela e mantida dentro da tela)
    void Resize(const Canvas& c, float step)
    {
        const float before = g_Settings.controllerScale;
        const float after = Clamp(std::round((before + step) * 10.0f) / 10.0f, 0.3f, 2.0f);
        if (after == before) return;
        const ImVec2 mouse = ImGui::GetIO().MousePos;
        const float ratio = after / before;
        g_Settings.controllerScale = after;
        g_Settings.controllerX = std::max(0.0f, mouse.x - (mouse.x - c.base.x) * ratio);
        g_Settings.controllerY = std::max(0.0f, mouse.y - (mouse.y - c.base.y) * ratio);
        WindowController::Reposition();
        Config::SaveSettings();
    }

    void Body(const Canvas& c, bool power)
    {
        // cabo
        for (int i = 0; i < 5; i++)
        {
            const float y = 1140.0f + i * 23;
            c.draw->AddRectFilled(c.P(526.0f - (i == 0) * 12, y), c.P(702.0f + (i == 0) * 12, y + 19),
                IM_COL32(26, 27, 30, 255), 9 * c.k);
        }
        const ImVec2 rim[] = { { 730, 15 }, { 903, 36 }, { 978, 92 }, { 1010, 195 }, { 1007, 480 }, { 964, 742 }, { 914, 1002 }, { 884, 1095 }, { 828, 1136 }, { 614, 1162 }, { 400, 1136 }, { 344, 1095 }, { 314, 1002 }, { 264, 742 }, { 221, 480 }, { 218, 195 }, { 250, 92 }, { 325, 36 }, { 498, 15 } };
        Fill(c, rim, IM_ARRAYSIZE(rim), 45.0f, IM_COL32(17, 18, 21, 255));
        ImVec2 face[IM_ARRAYSIZE(rim)];
        for (int i = 0; i < IM_ARRAYSIZE(rim); i++)
            face[i] = ImVec2(614 + (rim[i].x - 614) * 0.945f, 590 + (rim[i].y - 590) * 0.955f);
        Fill(c, face, IM_ARRAYSIZE(face), 45.0f, IM_COL32(45, 47, 52, 255));

        // alto-falante e led
        const ImVec2 speaker[] = { { 500, 40 }, { 728, 40 }, { 697, 102 }, { 664, 122 }, { 564, 122 }, { 531, 102 } };
        Fill(c, speaker, IM_ARRAYSIZE(speaker), 30.0f, IM_COL32(27, 28, 32, 255));
        if (power)
            for (int i = 3; i > 0; i--)
                c.draw->AddCircleFilled(c.P(562, 76), (18 + i * 12) * c.k, IM_COL32(40, 255, 60, 24), 24);
        c.draw->AddCircleFilled(c.P(562, 76), 17 * c.k, power ? IM_COL32(70, 255, 70, 255) : IM_COL32(40, 80, 42, 255), 24);
        const ImVec2 holes[] = { { 649, 68 }, { 683, 68 }, { 666, 91 } };
        for (const ImVec2& h : holes) c.draw->AddCircleFilled(c.P(h.x, h.y), 8 * c.k, IM_COL32(8, 8, 10, 255), 12);

        // selo embaixo do numero do tom
        c.draw->AddEllipse(c.P(614, 1068), ImVec2(155 * c.k, 36 * c.k), IM_COL32(68, 71, 78, 255), 0, 0,
            std::max(1.0f, 4 * c.k));
    }
}

ImVec2 WindowHandset::Size()
{
    const float screen = ImGui::GetIO().DisplaySize.y / 1080.0f;
    const float k = 0.42f * g_Settings.controllerScale * Clamp(screen, 0.6f, 2.0f);
    return ImVec2(DESIGN_W * k, DESIGN_H * k);
}

// devolve false quando o X e clicado
bool WindowHandset::Draw(Vehicle& vehicle, bool canClose, bool (&horn)[2])
{
    static int page = 0;   // 0 = botoes principais, 1 = AUX

    Canvas c;
    c.window = ImGui::GetCurrentWindow();
    c.draw = ImGui::GetWindowDrawList();
    c.base = ImGui::GetWindowPos();
    c.k = WindowHandset::Size().x / DESIGN_W;

    SirenAudio& audio = vehicle.audio;
    const bool lights = vehicle.AnyLightsOn();
    const bool siren = vehicle.SirenActive();

    Body(c, lights || siren || audio.hornOn || audio.horn2On);

    const ImU32 grey = IM_COL32(118, 125, 140, 255), white = IM_COL32(248, 250, 253, 255),
        pale = IM_COL32(172, 184, 205, 255), black = IM_COL32(14, 14, 16, 255),
        side = IM_COL32(8, 8, 9, 235);

    // abas laterais: a de cima passa o pattern, a de baixo volta
    const ImVec2 tab1[] = { { 88, 145 }, { 192, 145 }, { 192, 322 }, { 88, 322 } };
    const ImVec2 tab2[] = { { 88, 380 }, { 192, 380 }, { 192, 557 }, { 88, 557 } };
    const Press next = Key(c, "patternNext", tab1, 4, side);
    if (next.hovered) ImGui::SetTooltip("%s", TR("Proximo pattern", "Next pattern"));
    if (next.clicked) vehicle.StepPatterns(1);
    const Press back = Key(c, "patternBack", tab2, 4, side);
    if (back.hovered) ImGui::SetTooltip("%s", TR("Voltar pattern", "Previous pattern"));
    if (back.clicked) vehicle.StepPatterns(-1);

    // troca de pagina (botoes principais / AUX)
    const ImVec2 swap[] = { { 88, 920 }, { 192, 920 }, { 192, 1055 }, { 88, 1055 } };
    const Press change = Key(c, "page", swap, 4, side);
    Arrow(c, 140, 976, -1, IM_COL32(150, 152, 158, 255));
    if (change.hovered) ImGui::SetTooltip("%s", page ? TR("Voltar", "Back") : "AUX");
    if (change.clicked) page = !page;

    if (page == 0)
    {
        const ImVec2 pe[] = { { 282, 168 }, { 484, 168 }, { 478, 292 }, { 270, 292 } };
        const ImVec2 off[] = { { 524, 168 }, { 704, 168 }, { 716, 292 }, { 512, 292 } };
        const ImVec2 sir[] = { { 744, 168 }, { 946, 168 }, { 958, 292 }, { 750, 292 } };
        const ImVec2 patrol[] = { { 250, 325 }, { 444, 325 }, { 452, 455 }, { 272, 455 } };
        const ImVec2 pial[] = { { 784, 325 }, { 978, 325 }, { 956, 455 }, { 776, 455 } };
        const ImVec2 convoy[] = { { 292, 488 }, { 460, 488 }, { 504, 610 }, { 328, 610 } };
        const ImVec2 hornPts[] = { { 768, 488 }, { 936, 488 }, { 900, 610 }, { 724, 610 } };
        const ImVec2 emergency[] = { { 482, 308 }, { 746, 308 }, { 757, 442 }, { 700, 598 }, { 528, 598 }, { 471, 442 } };
        const ImVec2 pull[] = { { 350, 695 }, { 428, 650 }, { 516, 632 }, { 614, 628 }, { 712, 632 }, { 800, 650 }, { 878, 695 }, { 800, 742 }, { 712, 758 }, { 614, 762 }, { 516, 758 }, { 428, 742 } };
        const ImVec2 left[] = { { 372, 836 }, { 568, 836 }, { 576, 996 }, { 392, 996 } };
        const ImVec2 right[] = { { 660, 836 }, { 856, 836 }, { 836, 996 }, { 652, 996 } };

        const Press peKey = Key(c, "pe", pe, 4, StateColor(lights, grey, white, pale));
        LightbarIcon(c, black);
        if (peKey.clicked) vehicle.SetLights(!lights);
        if (peKey.hovered) ImGui::SetTooltip("P.E");

        if (Key(c, "off", off, 4, grey).clicked) vehicle.AllOff();
        Label(c, 614, 230, 150, 52, "OFF", black);

        if (Key(c, "siren", sir, 4, StateColor(siren, grey, IM_COL32(198, 212, 235, 255), white)).clicked)
            vehicle.SetSiren(!siren);
        Label(c, 850, 230, 180, 46, TR("SIRENE", "SIREN"), black);

        // no mobile "Patrulha" tambem nao tem funcao
        Key(c, "patrol", patrol, 4, grey);
        Label(c, 354, 390, 164, 40, TR("PATRULHA", "PATROL"), black);

        const Press pialKey = Key(c, "pial", pial, 4, audio.horn2On ? white : grey);
        Label(c, 874, 390, 160, 46, "PIAL", black);
        horn[1] = pialKey.held;

        if (Key(c, "convoy", convoy, 4, grey).clicked) vehicle.SyncPatterns();
        Label(c, 399, 549, 148, 40, TR("COMBOIO", "CONVOY"), black);

        const Press hornKey = Key(c, "horn", hornPts, 4, audio.hornOn ? white : grey);
        Label(c, 829, 549, 148, 44, "HORN", black);
        horn[0] = hornKey.held;

        const bool emergencyOn = lights && siren;
        if (Key(c, "emergency", emergency, 6, StateColor(emergencyOn, IM_COL32(204, 8, 20, 255),
            IM_COL32(255, 62, 70, 255), IM_COL32(255, 180, 185, 255))).clicked)
            vehicle.Emergency(!emergencyOn);
        Label(c, 614, 410, 262, 40, TR("EMERG\u00caNCIA", "EMERGENCY"), black);

        if (Key(c, "pull", pull, IM_ARRAYSIZE(pull), grey).clicked && g_Settings.pullFlash) vehicle.StartPullFlash();
        Label(c, 614, 695, 330, 46, TR("ABORDAGEM", "PULL OVER"), black);

        // setas: tom anterior / proximo tom da sirene
        if (Key(c, "toneDown", left, 4, grey).clicked) audio.ChangeTone(-1);
        Arrow(c, 477, 904, -1, black);
        if (Key(c, "toneUp", right, 4, grey).clicked) audio.ChangeTone(1);
        Arrow(c, 751, 904, 1, black);

        char tone[8];
        std::snprintf(tone, sizeof(tone), "%d", audio.tone + 1);
        Label(c, 614, 1088, 100, 84, tone, IM_COL32(255, 255, 255, 255));
    }
    else
    {
        // AUX: um botao por slot usado nesta viatura (ate 12, como no mobile)
        int shown = 0;
        for (int slot = 0; slot < Clamp(g_Settings.panelSlots, 1, 20) && shown < 12; slot++)
        {
            if (!vehicle.SlotExists(slot)) continue;
            const float x = 282.0f + (shown % 3) * 232.0f, y = 170.0f + (shown / 3) * 155.0f;
            const ImVec2 aux[] = { { x, y }, { x + 200, y }, { x + 200, y + 122 }, { x, y + 122 } };
            char label[16];
            std::snprintf(label, sizeof(label), "AUX %d", slot + 1);
            if (Key(c, label, aux, 4, StateColor(vehicle.SlotOn(slot), grey, white, pale)).clicked)
                vehicle.ToggleSlot(slot);
            Label(c, x + 100, y + 61, 170, 48, label, black);
            shown++;
        }
        if (!shown)
            Label(c, 614, 480, 600, 46, TR("SEM AUX NESTA VIATURA", "NO AUX ON THIS VEHICLE"), IM_COL32(190, 194, 205, 255));
    }

    bool stay = true;
    if (canClose)
    {
        const ImVec2 close[] = { { 88, 30 }, { 192, 30 }, { 192, 110 }, { 88, 110 } };
        const Press x = Key(c, "close", close, 4, side);
        Label(c, 140, 70, 60, 50, "X", IM_COL32(200, 203, 212, 255));
        if (x.clicked) stay = false;

        // tres pontinhos: mostra ou esconde cadeado, PC, + e -
        const ImVec2 dots[] = { { 88, 570 }, { 192, 570 }, { 192, 620 }, { 88, 620 } };
        const Press more = Key(c, "tools", dots, 4, side);
        for (int i = -1; i <= 1; i++)
            c.draw->AddCircleFilled(c.P(140.0f + i * 26, 595), 8 * c.k, IM_COL32(200, 203, 212, 255), 12);
        if (more.hovered)
            ImGui::SetTooltip("%s", g_Settings.handsetTools ? TR("Ocultar botoes", "Hide buttons")
                                                           : TR("Mostrar botoes", "Show buttons"));
        if (more.clicked)
        {
            g_Settings.handsetTools = !g_Settings.handsetTools;
            Config::SaveSettings();
        }

        if (g_Settings.handsetTools)
        {
            // fixar: trava o arrasto
            const ImVec2 lock[] = { { 88, 630 }, { 192, 630 }, { 192, 694 }, { 88, 694 } };
            const bool locked = g_Settings.handsetLocked;
            const Press pin = Key(c, "lock", lock, 4, locked ? white : side);
            Padlock(c, 140, 658, locked, locked ? black : IM_COL32(200, 203, 212, 255));
            if (pin.hovered)
                ImGui::SetTooltip("%s", locked ? TR("Soltar", "Unlock") : TR("Fixar no lugar", "Lock in place"));
            if (pin.clicked)
            {
                g_Settings.handsetLocked = !locked;
                Config::SaveSettings();
            }

            // voltar para o controlador de botoes do PC
            const ImVec2 style[] = { { 88, 702 }, { 192, 702 }, { 192, 766 }, { 88, 766 } };
            const Press s = Key(c, "style", style, 4, side);
            Label(c, 140, 734, 100, 44, "PC", IM_COL32(200, 203, 212, 255));
            if (s.hovered) ImGui::SetTooltip("%s", TR("Controlador de botoes", "Button controller"));
            if (s.clicked)
            {
                g_Settings.controllerHandset = false;
                WindowController::Reposition();
                Config::SaveSettings();
            }

            // tamanho: + e - de 10% em 10% (o mesmo "Tamanho" dos ajustes)
            const ImVec2 bigger[] = { { 88, 774 }, { 192, 774 }, { 192, 838 }, { 88, 838 } };
            const ImVec2 smaller[] = { { 88, 846 }, { 192, 846 }, { 192, 910 }, { 88, 910 } };
            const Press up = Key(c, "bigger", bigger, 4, side);
            Label(c, 140, 806, 60, 62, "+", IM_COL32(200, 203, 212, 255));
            const Press down = Key(c, "smaller", smaller, 4, side);
            Label(c, 140, 878, 60, 62, "-", IM_COL32(200, 203, 212, 255));
            if (up.hovered || down.hovered)
                ImGui::SetTooltip("%s: %d%%", TR("Tamanho", "Size"), (int)(g_Settings.controllerScale * 100 + 0.5f));
            if (up.clicked) Resize(c, 0.1f);
            if (down.clicked) Resize(c, -0.1f);
        }
    }
    return stay;
}
