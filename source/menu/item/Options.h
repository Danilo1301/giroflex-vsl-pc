#pragma once

#include "pch.h"
#include "imgui.h"

namespace Widgets {
    bool Choice(const char* label, int* value, const std::vector<std::string>& items);
}
