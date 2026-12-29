#pragma once

#include "pch.h"
#include "imgui.h"

namespace Widgets {
    bool BigButton(const char* label, bool active, ImU32 color, const ImVec2& size);
    bool DangerButton(const char* label, const ImVec2& size = ImVec2(0, 0));
    bool ConfirmPopup(const char* id, const char* message);
}
