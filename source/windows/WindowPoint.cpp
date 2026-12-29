#include "pch.h"
#include "windows/UICommon.h"

void WindowPoint::Page(Vehicle* vehicle)
{
    if (!vehicle || !g_Editor.group) return;
    LightGroup& g = *g_Editor.group;

    ImGui::Text("%s - %d %s", g.name.c_str(), (int)g.points.size(), TR("pontos", "points"));
    WindowEditingOptions::PointMarkersToggle();
    if (g.points.empty())
    {
        if (ImGui::Button(TR("Adicionar ponto", "Add point"))) g.AddPoint();
        return;
    }
    g_Editor.point = Clamp(g_Editor.point, 0, (int)g.points.size() - 1);

    const float side = ImGui::GetFrameHeight() * 1.25f;
    const int perRow = std::max(1, (int)(ImGui::GetContentRegionAvail().x / (side + ImGui::GetStyle().ItemSpacing.x)));
    for (int i = 0; i < (int)g.points.size(); i++)
    {
        if (i % perRow) ImGui::SameLine();
        ImGui::PushID(i);
        if (Widgets::BigButton(std::to_string(i + 1).c_str(), i == g_Editor.point,
            ImGui::GetColorU32(ImGuiCol_CheckMark), ImVec2(side, side)))
            g_Editor.point = i;
        ImGui::PopID();
    }

    Point& p = *g.points[g_Editor.point];
    ImGui::PushID(g_Editor.point);
    ImGui::BeginChild("##point");
    ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x * 0.52f);

    if (Widgets::Fold(TR("Posicao e visibilidade", "Position and visibility"), true))
    {
        DummyCombo(TR("Acompanhar dummy##p", "Follow dummy##p"), vehicle, p.followDummy, TR("[igual ao grupo]", "[same as group]"));
        ImGui::DragFloat3("X / Y / Z", &p.position.x, 0.003f, -10.0f, 10.0f, "%.3f");
        if (ImGui::Button(TR("Zerar posicao", "Reset position"))) p.position = CVector(0, 0, 0);
        Widgets::Toggle(TR("Esconder corona (so LED/sombra/reflexo)", "Hide corona (LED/shadow only)"), &p.hideCorona);
        int direction = (int)p.direction;
        if (Widgets::Choice(TR("Direcao do ponto", "Point direction"), &direction,
            { TR("Frente", "Front"), TR("Igual ao grupo", "Same as group"), TR("Tras", "Back"), TR("Lados", "Sides") }))
            p.direction = (eSirenDirection)direction;
        if (g.isPositionLightGroup)
        {
            int position = (int)p.sirenPosition;
            if (Widgets::Choice(TR("Posicao na barra", "Bar position"), &position,
                { TR("Esquerda", "Left"), TR("Meio", "Middle"), TR("Direita", "Right") }))
                p.sirenPosition = (eSirenPosition)position;
        }
    }
    if (Widgets::Fold(TR("Cores do ponto", "Point colors")))
    {
        Widgets::Toggle(TR("Cor de corona propria", "Own corona color"), &p.useCustomColor);
        if (p.useCustomColor) Widgets::Color(TR("Corona", "Corona"), p.customColor, g_Settings.presetsCorona, true);
        Widgets::Toggle(TR("Cores de LED proprias", "Own LED colors"), &p.useCustomLedColor);
        if (p.useCustomLedColor)
        {
            Widgets::Color(TR("LED aceso", "LED on"), p.ledColorOn, g_Settings.presetsLed);
            Widgets::Color(TR("LED apagado##p", "LED off##p"), p.ledColorOff, g_Settings.presetsLed);
        }

        char object[48];
        std::snprintf(object, sizeof(object), "%s", p.object.c_str());
        if (ImGui::InputText(TR("Objeto que muda de cor", "Color-changing object"), object, sizeof(object))) p.object = object;
        Widgets::Help(TR("Nome de um objeto do modelo que recebe a cor deste ponto (opcional).",
            "Model object that receives this point's color (optional)."));
    }
    if (Widgets::Fold(TR("Ponto branco", "White center"))) WindowWhiteCorona::Section(vehicle, g, p);
    if (ImGui::Button(TR("Rotator deste ponto...", "This point's rotator..."))) WindowMain::OpenRotators();
    if (Widgets::Fold(TR("Sombras do ponto", "Point shadows"))) WindowShadow::PointSection(p);

    ImGui::PopItemWidth();
    ImGui::EndChild();
    ImGui::PopID();
}

