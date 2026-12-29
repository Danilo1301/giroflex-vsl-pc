#pragma once

#include "pch.h"

// Avisos curtos na tela
class TipMessage {
public:
    static void Add(const std::string& text, bool error = false);
    static bool Empty();
    static void Draw();   // entre ImGui::NewFrame e Render
};
