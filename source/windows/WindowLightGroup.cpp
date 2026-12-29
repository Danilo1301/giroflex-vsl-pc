#include "pch.h"
#include "windows/UICommon.h"

namespace {
    enum Fold { FOLD_NONE = -1, FOLD_BASIC, FOLD_COLORS, FOLD_PATTERNS, FOLD_CORONA, FOLD_LEDS, FOLD_SHADOW, FOLD_LIGHT, FOLD_MORE };
    int openFold = FOLD_NONE;      // secao pedida pelo "ajustar" de um botao

    std::vector<std::string> Directions()
    {
        return { TR("Frente", "Front"), TR("Ambos", "Both"), TR("Tras", "Back"), TR("Lados", "Sides") };
    }
    // um botao grande liga/desliga; "ajustar" abre a secao correspondente
    void Card(const char* title, bool on, const std::function<void(bool)>& set, int fold, float width)
    {
        ImGui::BeginGroup();
        ImGui::PushID(title);
        const float font = ImGui::GetFontSize();
        const float h = font * 3.2f;
        const ImVec2 p = ImGui::GetCursorScreenPos();
        ImGui::SetNextItemAllowOverlap();
        if (ImGui::InvisibleButton("toggle", ImVec2(width, h))) set(!on);
        const bool hover = ImGui::IsItemHovered();
        ImDrawList* draw = ImGui::GetWindowDrawList();
        ImVec4 fill = ImGui::GetStyleColorVec4(on ? ImGuiCol_CheckMark : ImGuiCol_FrameBg);
        if (on) fill.w = hover ? 0.95f : 0.80f;
        else if (hover) fill = ImGui::GetStyleColorVec4(ImGuiCol_FrameBgHovered);
        draw->AddRectFilled(p, ImVec2(p.x + width, p.y + h), ImGui::GetColorU32(fill), 9.0f);
        ImGui::PushFont(Menu::bold);
        draw->AddText(ImVec2(p.x + 11, p.y + h * 0.13f), IM_COL32_WHITE, title);
        ImGui::PopFont();
        const ImU32 soft = on ? IM_COL32(255, 255, 255, 215) : IM_COL32(135, 143, 163, 255);
        draw->AddText(ImVec2(p.x + 11, p.y + h * 0.56f), soft, on ? TR("Ligado", "On") : TR("Desligado", "Off"));

        // "ajustar" no canto do proprio botao
        const char* adjust = TR("ajustar >", "adjust >");
        const ImVec2 text = ImGui::CalcTextSize(adjust);
        const ImVec2 corner(p.x + width - text.x - 16, p.y + h - text.y - 7);
        ImGui::SetCursorScreenPos(corner);
        if (ImGui::InvisibleButton("adjust", ImVec2(text.x + 12, text.y + 5))) { openFold = fold; WindowMain::SetPage(1); }
        draw->AddText(ImVec2(corner.x + 6, corner.y + 2), ImGui::IsItemHovered() ? IM_COL32_WHITE : soft, adjust);
        ImGui::SetCursorScreenPos(ImVec2(p.x, p.y + h));
        ImGui::Dummy(ImVec2(width, 0));
        ImGui::PopID();
        ImGui::EndGroup();
    }
    bool Section(const char* title, int fold, bool open = false)
    {
        const bool asked = openFold == fold;
        if (asked) ImGui::SetNextItemOpen(true);
        const bool shown = Widgets::Fold(title, open);
        if (asked) { ImGui::SetScrollHereY(0.0f); openFold = FOLD_NONE; }
        return shown;
    }
}

void WindowLightGroup::General(Vehicle* vehicle, LightGroup& g)
{
    char name[64];
    std::snprintf(name, sizeof(name), "%s", g.name.c_str());
    if (ImGui::InputText(TR("Nome", "Name"), name, sizeof(name))) g.name = name;

    int count = (int)g.points.size();
    if (ImGui::SliderInt(TR("Numero de luzes", "Number of lights"), &count, 0, 50)) g.SetNumberOfPoints(count);

    DummyCombo(TR("Acompanhar dummy", "Follow dummy"), vehicle, g.followDummy, TR("[veiculo]", "[vehicle]"));
    Widgets::Help(TR("As coronas giram e andam junto com o dummy. X / Y / Z passa a ser relativo a ele (zere para ficar em cima).",
        "Coronas rotate and move with the dummy. X / Y / Z becomes relative to it (zero it to sit on top)."));
    ImGui::DragFloat3("X / Y / Z", &g.offset.x, 0.005f, -10.0f, 10.0f, "%.3f");
    ImGui::DragFloat(TR("Distancia entre luzes", "Light spacing"), &g.distance, 0.003f, 0.0f, 5.0f, "%.3f");
    ImGui::DragFloat(TR("Curva", "Curve"), &g.curve, 0.001f, -2.0f, 2.0f, "%.3f");
    Widgets::Toggle(TR("Posicoes livres (ignora distancia/curva)", "Free positions (ignore spacing/curve)"),
        &g.pointsPositionFixed);
    int direction = (int)g.direction;
    if (Widgets::Choice(TR("Direcao visivel", "Visible direction"), &direction, Directions()))
        g.direction = (eSirenDirection)direction;
}

// devolve false se o grupo foi excluido
bool WindowLightGroup::More(Vehicle* vehicle, LightGroup& g)
{
    int slot = g.lightSlot + 1;
    if (ImGui::SliderInt(TR("Slot (botao AUX)", "Slot (AUX button)"), &slot, 1, 20)) g.lightSlot = slot - 1;
    ImGui::SliderInt(TR("Botao de pattern (1 ou 2)", "Pattern button (1 or 2)"), &g.patternSwitchId, 1, 2);
    Widgets::Toggle(TR("Sempre aceso", "Always on"), &g.alwaysEnabled);
    Widgets::Toggle(TR("Acender junto com o giroflex", "Turn on with lights"), &g.enableWithLights);
    Widgets::Toggle(TR("Luzes fixas (nao piscar)", "Steady lights (no blinking)"), &g.freezeLights);
    Widgets::Toggle(TR("Grupo de posicao (esq./meio/dir.)", "Position group (left/middle/right)"),
        &g.isPositionLightGroup);

    int mods = g.keybind.Mods();
    if (Widgets::KeyButton(TR("Tecla do painel deste grupo", "Panel key for this group"), &g.keybind.key, &mods))
    {
        g.keybind.ctrl = mods & 1;
        g.keybind.shift = (mods & 2) != 0;
        g.keybind.alt = (mods & 4) != 0;
    }

    ImGui::Spacing();
    if (Widgets::DangerButton(TR("Excluir grupo", "Delete group"))) ImGui::OpenPopup("delete");
    if (Widgets::ConfirmPopup("delete", TR("Excluir este grupo de luzes?", "Delete this light group?")))
    {
        auto& groups = LightGroups::Get(vehicle->model);
        for (int i = 0; i < (int)groups.size(); i++)
        {
            if (groups[i].get() != &g) continue;
            Vehicles::Forget(&g);
            LightGroups::Remove(vehicle->model, i);
            g_Editor.group = nullptr;
            WindowMain::SetPage(0);
            return false;
        }
    }
    return true;
}

void WindowLightGroup::Cards(LightGroup& g)
{
    const float width = std::floor((ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x * 2) / 3.0f);
    ImGui::PushID("cards");
    Card("LEDs 3D", g.leds.Any(), [&](bool v) { g.leds.useLightbarLeds = g.leds.useNormalLeds = v; }, FOLD_LEDS, width);
    ImGui::SameLine();
    Card(TR("Sombra no chao", "Ground shadow"), g.ground.render, [&](bool v) { g.ground.render = v; }, FOLD_SHADOW, width);
    ImGui::SameLine();
    Card("Flare", g.useFlare, [&](bool v) { g.useFlare = v; }, FOLD_CORONA, width);
    Card(TR("Ponto branco", "White center"), g.useSmallWhiteCorona, [&](bool v) { g.useSmallWhiteCorona = v; }, FOLD_COLORS, width);
    ImGui::SameLine();
    Card(TR("Luz simples", "Simple light"), g.renderPointLight, [&](bool v) { g.renderPointLight = v; }, FOLD_LIGHT, width);
    ImGui::SameLine();
    Card(TR("Reflexo realista", "Real reflection"), g.realisticReflection, [&](bool v) { g.realisticReflection = v; }, FOLD_LIGHT, width);
    ImGui::PopID();
}

void WindowLightGroup::Page(Vehicle* vehicle)
{
    if (!vehicle || !g_Editor.group) return;
    LightGroup& g = *g_Editor.group;

    ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x * 0.52f);
    WindowLightGroup::Cards(g);
    ImGui::Spacing();

    if (Section(TR("Posicao e quantidade", "Position and count"), FOLD_BASIC, true)) General(vehicle, g);
    if (Section(TR("Cores", "Colors"), FOLD_COLORS)) WindowCorona::Colors(g);
    if (Section("Patterns", FOLD_PATTERNS)) WindowSelectPattern::Group(vehicle, g);
    if (Section(TR("Corona e flare", "Corona and flare"), FOLD_CORONA)) WindowCorona::Corona(g);
    if (Section("LEDs 3D", FOLD_LEDS)) WindowLightbarLed::Section(vehicle, g);
    if (Section(TR("Sombra", "Shadow"), FOLD_SHADOW)) WindowShadow::Group(g);
    if (Section(TR("Luz e reflexo", "Light and reflection"), FOLD_LIGHT)) WindowReflection::Section(g);
    // por ultimo: "g" nao pode mais ser usado depois de excluir
    if (Section(TR("Mais opcoes (tecla, slot, excluir)", "More (key, slot, delete)"), FOLD_MORE)) More(vehicle, g);

    ImGui::PopItemWidth();
}

