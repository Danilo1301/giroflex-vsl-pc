#include "pch.h"
#include "menu/TipMessage.h"
#include "imgui.h"

namespace {
    struct ToastLine { std::string text; bool error; unsigned until; };
    std::vector<ToastLine> toasts;
}

void TipMessage::Add(const std::string& text, bool error)
{
    toasts.push_back({ text, error, GetTickCount() + 2800 });
    if (toasts.size() > 4) toasts.erase(toasts.begin());
}

bool TipMessage::Empty() { return toasts.empty(); }

void TipMessage::Draw()
{
    const unsigned now = GetTickCount();
    toasts.erase(std::remove_if(toasts.begin(), toasts.end(), [now](const ToastLine& t) { return t.until < now; }),
        toasts.end());

    ImDrawList* draw = ImGui::GetForegroundDrawList();
    const ImVec2 size = ImGui::GetIO().DisplaySize;
    float y = size.y * 0.12f;
    for (const ToastLine& t : toasts)
    {
        const ImVec2 text = ImGui::CalcTextSize(t.text.c_str());
        const ImVec2 a(size.x * 0.5f - text.x * 0.5f - 14, y), b(size.x * 0.5f + text.x * 0.5f + 14, y + text.y + 14);
        draw->AddRectFilled(a, b, IM_COL32(17, 19, 26, 235), 8.0f);
        draw->AddRect(a, b, t.error ? IM_COL32(230, 70, 80, 255) : IM_COL32(60, 135, 250, 255), 8.0f);
        draw->AddText(ImVec2(a.x + 14, a.y + 7), IM_COL32_WHITE, t.text.c_str());
        y = b.y + 6;
    }
}
