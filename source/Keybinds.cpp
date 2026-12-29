#include "pch.h"
#include "Keybinds.h"

Keybind Keybinds::openMenu{ 'L', 1 };
Keybind Keybinds::toggleLights{ 'J', 1 };
Keybind Keybinds::openController{ 'K', 1 };
Keybind Keybinds::reloadConfig{ 'R', 1 };
Keybind Keybinds::toggleDebug{ 'D', 3 };
Keybind Keybinds::siren{ 0, 0 };
Keybind Keybinds::horn{ 0, 0 };
Keybind Keybinds::horn2{ 0, 0 };
Keybind Keybinds::nextTone{ 'H', 1 };
Keybind Keybinds::pattern1{ 0, 0 };
Keybind Keybinds::pattern2{ 0, 0 };
Keybind Keybinds::patternNext{ 0xBB, 0 };
Keybind Keybinds::patternPrev{ 0xBD, 0 };

void Keybinds::Reset()
{
    openMenu = Keybind{ 'L', 1 };
    toggleLights = Keybind{ 'J', 1 };
    openController = Keybind{ 'K', 1 };
    reloadConfig = Keybind{ 'R', 1 };
    toggleDebug = Keybind{ 'D', 3 };
    siren = Keybind{ 0, 0 };
    horn = Keybind{ 0, 0 };
    horn2 = Keybind{ 0, 0 };
    nextTone = Keybind{ 'H', 1 };
    pattern1 = Keybind{ 0, 0 };
    pattern2 = Keybind{ 0, 0 };
    patternNext = Keybind{ 0xBB, 0 };
    patternPrev = Keybind{ 0xBD, 0 };
}
