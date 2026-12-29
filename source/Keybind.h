#pragma once

// Tecla: codigo virtual do Windows (0 = sem tecla) + modificadores (1=Ctrl 2=Shift 4=Alt)
struct Keybind {
    int key = 0;
    int mods = 0;
};
