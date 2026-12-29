#pragma once

#include "pch.h"
#include "imgui.h"

namespace Widgets {
    void Section(const char* title);
    bool Fold(const char* title, bool open = false);   // secao recolhivel
    void Help(const char* text);
}
