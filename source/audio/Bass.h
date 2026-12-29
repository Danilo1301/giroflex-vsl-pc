#pragma once

#include "pch.h"

// BASS carregado em tempo de execucao (bass.dll do CLEO 4 ou ao lado do .asi).
// Sem a DLL o mod funciona normalmente, apenas sem os audios personalizados.
namespace Bass {
    typedef unsigned long Handle;

    bool Init(HWND window);
    void Shutdown();
    bool Ready();

    Handle Load(const std::filesystem::path& file, bool loop);
    void Free(Handle stream);
    void Play(Handle stream, bool restart = false);
    void Pause(Handle stream);
    void Stop(Handle stream);
    bool IsPlaying(Handle stream);
    void Volume(Handle stream, float volume);
    void Echo(Handle stream, float wet, float feedback, float delayMs);
}
