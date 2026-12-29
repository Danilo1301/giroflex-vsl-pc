#include "pch.h"
#include "menu/PositionEditor.h"
#include "windows/UICommon.h"

namespace {
    bool Project(const CVector& world, ImVec2& out)
    {
        RwV3d in = { world.x, world.y, world.z }, screen;
        float w, h;
        if (!CSprite::CalcScreenCoors(in, &screen, &w, &h, false, false)) return false;
        const ImVec2 display = ImGui::GetIO().DisplaySize;
        out = ImVec2(screen.x * display.x / RsGlobal.maximumWidth, screen.y * display.y / RsGlobal.maximumHeight);
        return true;
    }
}

// Numeros dos pontos no veiculo; clique seleciona, arraste move
void PositionEditor::Draw()
{
    static int dragging = -1;
    static LightGroup* dragGroup = nullptr;

    Vehicle* vehicle = Vehicles::Target();
    if (!vehicle) return;

    ImGuiIO& io = ImGui::GetIO();
    ImDrawList* draw = ImGui::GetBackgroundDrawList();

    if (g_Editor.debug)
    {
        for (const std::string& name : vehicle->FrameNames())
        {
            RwFrame* frame = vehicle->FindFrame(name);
            if (!frame) continue;
            const RwMatrix* m = RwFrameGetLTM(frame);
            ImVec2 pos;
            if (Project(CVector(m->pos.x, m->pos.y, m->pos.z), pos))
                draw->AddText(pos, IM_COL32(255, 230, 90, 255), name.c_str());
        }
    }

    LightGroup* group = g_Editor.group;
    if (!group || !g_Editor.editing || !g_Settings.showPoints) { dragging = -1; return; }

    GroupState* state = vehicle->State(group);
    CVehicle* veh = vehicle->veh;
    const float radius = ImGui::GetFontSize() * 0.55f;

    auto local = [&](int i) {
        return state && i < (int)state->leds.size() ? state->leds[i].local : group->PointOffset(i);
    };

    int hovered = -1;
    for (int i = 0; i < (int)group->points.size(); i++)
    {
        ImVec2 pos;
        if (!Project(ToWorld(veh, local(i)), pos)) continue;
        const float dx = io.MousePos.x - pos.x, dy = io.MousePos.y - pos.y;
        const bool over = !io.WantCaptureMouse && dx * dx + dy * dy <= radius * radius * 1.7f;
        if (over) hovered = i;

        const bool selected = i == g_Editor.point;
        draw->AddCircleFilled(pos, radius, selected ? ImGui::GetColorU32(ImGuiCol_CheckMark) : IM_COL32(18, 20, 28, 215));
        draw->AddCircle(pos, radius, over || selected ? IM_COL32_WHITE : IM_COL32(170, 180, 200, 220), 0, over ? 2.5f : 1.3f);
        char text[8];
        std::snprintf(text, sizeof(text), "%d", i + 1);
        const ImVec2 size = ImGui::CalcTextSize(text);
        draw->AddText(ImVec2(pos.x - size.x * 0.5f, pos.y - size.y * 0.5f), IM_COL32_WHITE, text);
    }

    if (hovered >= 0 && io.MouseClicked[0])
    {
        dragging = hovered;
        dragGroup = group;
        g_Editor.point = hovered;
        WindowMain::SetPage(2);
    }
    if (!io.MouseDown[0] || dragGroup != group || dragging >= (int)group->points.size()) dragging = -1;

    if (dragging >= 0 && (io.MouseDelta.x != 0.0f || io.MouseDelta.y != 0.0f))
    {
        // converte o movimento do mouse em deslocamento no espaco do veiculo
        const CVector origin = local(dragging);
        const CVector ex(1, 0, 0);
        const CVector ey = io.KeyShift ? CVector(0, 0, 1) : CVector(0, 1, 0);
        ImVec2 p0, px, py;
        const float unit = 0.25f;
        if (Project(ToWorld(veh, origin), p0)
            && Project(ToWorld(veh, CVector(origin.x + ex.x * unit, origin.y, origin.z)), px)
            && Project(ToWorld(veh, CVector(origin.x, origin.y + ey.y * unit, origin.z + ey.z * unit)), py))
        {
            const float ax = (px.x - p0.x) / unit, ay = (px.y - p0.y) / unit;
            const float bx = (py.x - p0.x) / unit, by = (py.y - p0.y) / unit;
            const float det = ax * by - bx * ay;
            if (std::fabs(det) > 200.0f)
            {
                const float u = Clamp((io.MouseDelta.x * by - bx * io.MouseDelta.y) / det, -0.3f, 0.3f);
                const float v = Clamp((ax * io.MouseDelta.y - io.MouseDelta.x * ay) / det, -0.3f, 0.3f);
                Point& point = *group->points[dragging];
                point.position.x += u;
                point.position.y += ey.y * v;
                point.position.z += ey.z * v;
            }
        }
    }
}
