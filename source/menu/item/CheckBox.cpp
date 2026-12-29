#include "pch.h"
#include "menu/item/Widgets.h"
#include "menu/Menu.h"
#include "input/Input.h"
#include "imgui_internal.h"

namespace Widgets {

bool Toggle(const char* label, bool* value)
{
    const float h = ImGui::GetFrameHeight() * 0.82f;
    const float w = h * 1.85f;
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    const float textWidth = ImGui::CalcTextSize(label, nullptr, true).x;

    const bool clicked = ImGui::InvisibleButton(label, ImVec2(w + ImGui::GetStyle().ItemInnerSpacing.x + textWidth,
        ImGui::GetFrameHeight()));
    if (clicked) *value = !*value;

    const float y = pos.y + (ImGui::GetFrameHeight() - h) * 0.5f;
    ImDrawList* draw = ImGui::GetWindowDrawList();
    const ImU32 track = *value ? ImGui::GetColorU32(ImGuiCol_CheckMark)
        : ImGui::GetColorU32(ImGui::IsItemHovered() ? ImGuiCol_FrameBgHovered : ImGuiCol_FrameBg);
    draw->AddRectFilled(ImVec2(pos.x, y), ImVec2(pos.x + w, y + h), track, h * 0.5f);
    draw->AddCircleFilled(ImVec2(pos.x + (*value ? w - h * 0.5f : h * 0.5f), y + h * 0.5f), h * 0.38f, IM_COL32_WHITE);

    const char* end = ImGui::FindRenderedTextEnd(label);
    draw->AddText(ImVec2(pos.x + w + ImGui::GetStyle().ItemInnerSpacing.x, pos.y + ImGui::GetStyle().FramePadding.y),
        ImGui::GetColorU32(ImGuiCol_Text), label, end);
    return clicked;
}

}
