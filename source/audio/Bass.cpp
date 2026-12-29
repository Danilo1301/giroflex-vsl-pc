#include "pch.h"
#include "Bass.h"

namespace {
    // assinaturas da API publica do BASS 2.4
    typedef int (WINAPI* InitFn)(int, unsigned long, unsigned long, HWND, const void*);
    typedef int (WINAPI* ErrorFn)();
    typedef unsigned long (WINAPI* CreateFn)(int, const void*, unsigned long long, unsigned long long, unsigned long);
    typedef int (WINAPI* HandleFn)(unsigned long);
    typedef int (WINAPI* PlayFn)(unsigned long, int);
    typedef unsigned long (WINAPI* ActiveFn)(unsigned long);
    typedef int (WINAPI* AttrFn)(unsigned long, unsigned long, float);
    typedef unsigned long (WINAPI* SetFxFn)(unsigned long, unsigned long, int);
    typedef int (WINAPI* FxParamFn)(unsigned long, const void*);

    constexpr unsigned long FLAG_LOOP = 4;
    constexpr unsigned long FLAG_UNICODE = 0x80000000UL;
    constexpr unsigned long ATTRIB_VOL = 2;
    constexpr unsigned long FX_DX8_ECHO = 3;
    constexpr int ERROR_ALREADY = 14;
    constexpr unsigned long ACTIVE_PLAYING = 1;

    struct EchoParams { float wetDry, feedback, leftDelay, rightDelay; int panDelay; };

    HMODULE module = nullptr;
    bool ready = false;
    InitFn pInit; ErrorFn pError; CreateFn pCreate; HandleFn pFree, pPause, pStop; PlayFn pPlay;
    ActiveFn pActive; AttrFn pAttr; SetFxFn pSetFx; FxParamFn pFxParam;

    template <class T> bool Bind(T& fn, const char* name)
    {
        fn = reinterpret_cast<T>(reinterpret_cast<void*>(GetProcAddress(module, name)));
        return fn != nullptr;
    }
}

namespace Bass {
    bool Init(HWND window)
    {
        if (ready) return true;

        module = GetModuleHandleA("bass.dll");
        if (!module) module = LoadLibraryA(PLUGIN_PATH("bass.dll"));
        if (!module) module = LoadLibraryA("bass.dll");
        if (!module)
        {
            LOG("[Audio] bass.dll nao encontrada - audios personalizados desativados");
            return false;
        }

        bool ok = Bind(pInit, "BASS_Init");
        ok &= Bind(pError, "BASS_ErrorGetCode");
        ok &= Bind(pCreate, "BASS_StreamCreateFile");
        ok &= Bind(pFree, "BASS_StreamFree");
        ok &= Bind(pPlay, "BASS_ChannelPlay");
        ok &= Bind(pPause, "BASS_ChannelPause");
        ok &= Bind(pStop, "BASS_ChannelStop");
        ok &= Bind(pActive, "BASS_ChannelIsActive");
        ok &= Bind(pAttr, "BASS_ChannelSetAttribute");
        ok &= Bind(pSetFx, "BASS_ChannelSetFX");
        ok &= Bind(pFxParam, "BASS_FXSetParameters");
        if (!ok) return false;

        // o CLEO normalmente ja inicializou o dispositivo
        ready = pInit(-1, 44100, 0, window, nullptr) || pError() == ERROR_ALREADY;
        if (!ready) LOG("[Audio] BASS_Init falhou: " << pError());
        return ready;
    }

    void Shutdown() { ready = false; }
    bool Ready() { return ready; }

    Handle Load(const std::filesystem::path& file, bool loop)
    {
        std::error_code ec;
        if (!ready || file.empty() || !std::filesystem::exists(file, ec)) return 0;
        const std::wstring wide = file.wstring();
        return pCreate(0, wide.c_str(), 0, 0, FLAG_UNICODE | (loop ? FLAG_LOOP : 0));
    }

    void Free(Handle h) { if (ready && h) pFree(h); }
    void Play(Handle h, bool restart) { if (ready && h) pPlay(h, restart ? 1 : 0); }
    void Pause(Handle h) { if (ready && h) pPause(h); }
    void Stop(Handle h) { if (ready && h) pStop(h); }
    bool IsPlaying(Handle h) { return ready && h && pActive(h) == ACTIVE_PLAYING; }
    void Volume(Handle h, float v) { if (ready && h) pAttr(h, ATTRIB_VOL, Clamp(v, 0.0f, 5.0f)); }

    void Echo(Handle h, float wet, float feedback, float delayMs)
    {
        if (!ready || !h) return;
        const unsigned long fx = pSetFx(h, FX_DX8_ECHO, 1);
        if (!fx) return;
        const float delay = Clamp(delayMs, 20.0f, 500.0f);
        const EchoParams params = { Clamp(wet, 0.0f, 100.0f), Clamp(feedback, 0.0f, 100.0f), delay, delay * 1.05f, 0 };
        pFxParam(fx, &params);
    }
}
