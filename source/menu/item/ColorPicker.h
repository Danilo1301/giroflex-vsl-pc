#pragma once

#include "pch.h"
#include "imgui.h"

namespace Widgets {
    ImU32 ToU32(const CRGBA& c, int alpha = 255);
    bool Color(const char* label, CRGBA& color, std::vector<CRGBA>& presets, bool alpha = false);
}
