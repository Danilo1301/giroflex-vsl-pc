#pragma once

#include "Bass.h"

// data/audios/vehicles/<grupo>/{vehicles.ini, horn, horn2, siren1..N}
struct SirenGroup {
    std::string name;
    std::set<int> models;
    std::vector<std::filesystem::path> sirens;
    std::filesystem::path horn, horn2;
};

class AudioLibrary {
public:
    static void Load();
    static const SirenGroup* ForModel(int model, bool allowDefault);
    static std::vector<std::filesystem::path> radios;

    static void PlayToggleSound(float volume);
    static void Shutdown();

private:
    static std::vector<std::unique_ptr<SirenGroup>> groups;
    static std::string defaultGroup;
    static Bass::Handle toggleSound;
};

// Sirene e buzinas de um veiculo
class SirenAudio {
public:
    bool sirenOn = false;
    bool hornOn = false;
    bool horn2On = false;
    int tone = 0;

    ~SirenAudio() { Unload(); }

    void Setup(const SirenGroup* group);
    bool Available() const { return group != nullptr; }
    bool HasHorn() const { return group && !group->horn.empty(); }
    int ToneCount() const { return (int)sirens.size(); }

    void SetSiren(bool on);
    void SetTone(int index);
    void ChangeTone(int delta);
    void SetHorn(bool on);
    void SetHorn2(bool on);
    void StopAll();

    void SetVolume(float siren, float horn);
    void SetPaused(bool paused);
    void UpdateRandomTone(int dt);      // somente viaturas de NPC
    void Unload();

private:
    const SirenGroup* group = nullptr;
    std::vector<Bass::Handle> sirens;
    Bass::Handle horn = 0, horn2 = 0;
    bool loaded = false;
    bool paused = false;
    int randomTimer = 0;
    int randomLimit = 10000;
    int randomTone = -2;               // -2 nenhum, -1 buzina

    void EnsureLoaded();
    void Apply();
};

// Radio da policia (somente o jogador)
class PoliceRadio {
public:
    static int index;
    static bool playing;

    static void Toggle();
    static void Select(int i);
    static void Stop();
    static void Update(float volume, bool paused);

private:
    static Bass::Handle stream;
    static bool wasPaused;
};
