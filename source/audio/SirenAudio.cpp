#include "pch.h"
#include "SirenAudio.h"
#include "Config.h"

namespace fs = std::filesystem;

std::vector<std::unique_ptr<SirenGroup>> AudioLibrary::groups;
std::string AudioLibrary::defaultGroup;
Bass::Handle AudioLibrary::toggleSound = 0;
std::vector<fs::path> AudioLibrary::radios;

int PoliceRadio::index = 0;
bool PoliceRadio::playing = false;
Bass::Handle PoliceRadio::stream = 0;
bool PoliceRadio::wasPaused = false;

static fs::path FindAudio(const fs::path& dir, const std::string& stem)
{
    std::error_code ec;
    for (const char* ext : { ".wav", ".mp3", ".ogg" })
    {
        const fs::path p = dir / (stem + ext);
        if (fs::exists(p, ec)) return p;
    }
    return {};
}

static bool IsAudio(const fs::path& p)
{
    const std::string e = Lower(p.extension().string());
    return e == ".wav" || e == ".mp3" || e == ".ogg";
}

// leitor de .ini simples: devolve os valores de uma secao
static std::map<std::string, std::string> ReadIni(const fs::path& file, const std::string& section)
{
    std::map<std::string, std::string> out;
    std::ifstream in(file);
    std::string line, current;
    auto trim = [](std::string s) {
        const size_t a = s.find_first_not_of(" \t\r\n\"");
        const size_t b = s.find_last_not_of(" \t\r\n\"");
        return a == std::string::npos ? std::string() : s.substr(a, b - a + 1);
    };
    while (std::getline(in, line))
    {
        line = trim(line);
        if (line.empty() || line[0] == ';' || line[0] == '#') continue;
        if (line[0] == '[') { current = line.substr(1, line.find(']') - 1); continue; }
        const size_t eq = line.find('=');
        if (eq != std::string::npos && SameText(current, section))
            out[trim(line.substr(0, eq))] = trim(line.substr(eq + 1));
    }
    return out;
}

void AudioLibrary::Load()
{
    groups.clear();
    radios.clear();

    const fs::path root = Config::DataPath() / "audios";
    std::error_code ec;
    fs::create_directories(root / "vehicles", ec);
    fs::create_directories(root / "radio", ec);

    auto config = ReadIni(root / "vehicles" / "config.ini", "Config");
    defaultGroup = config["defaultGroup"];

    for (fs::directory_iterator it(root / "vehicles", ec), end; !ec && it != end; it.increment(ec))
    {
        std::error_code ec2;
        if (!it->is_directory(ec2)) continue;
        const fs::path dir = it->path();

        auto group = std::make_unique<SirenGroup>();
        group->name = dir.filename().string();
        for (const auto& pair : ReadIni(dir / "vehicles.ini", "Compatible_Vehicles"))
        {
            const int id = std::atoi(pair.second.c_str());
            if (id > 0) group->models.insert(id);
        }
        group->horn = FindAudio(dir, "horn");
        group->horn2 = FindAudio(dir, "horn2");
        for (int i = 1; i <= 32; i++)
        {
            const fs::path siren = FindAudio(dir, "siren" + std::to_string(i));
            if (siren.empty()) break;
            group->sirens.push_back(siren);
        }
        if (!group->sirens.empty() || !group->horn.empty()) groups.push_back(std::move(group));
    }

    ec.clear();
    for (fs::directory_iterator it(root / "radio", ec), end; !ec && it != end; it.increment(ec))
        if (IsAudio(it->path())) radios.push_back(it->path());
    std::sort(radios.begin(), radios.end());

    Bass::Free(toggleSound);
    toggleSound = Bass::Load(FindAudio(root, "siren_toggle"), false);

    LOG("[Audio] " << groups.size() << " grupos de sirene, " << radios.size() << " radios");
}

const SirenGroup* AudioLibrary::ForModel(int model, bool allowDefault)
{
    for (const auto& g : groups)
        if (g->models.count(model)) return g.get();
    if (allowDefault)
        for (const auto& g : groups)
            if (SameText(g->name, defaultGroup)) return g.get();
    return nullptr;
}

void AudioLibrary::PlayToggleSound(float volume)
{
    Bass::Volume(toggleSound, volume);
    Bass::Play(toggleSound, true);
}

void AudioLibrary::Shutdown()
{
    Bass::Free(toggleSound);
    toggleSound = 0;
    PoliceRadio::Stop();
}

// ---------------- SirenAudio ----------------

void SirenAudio::Setup(const SirenGroup* g)
{
    if (g == group) return;
    Unload();
    group = g;
}

void SirenAudio::EnsureLoaded()
{
    if (loaded || !group || !Bass::Ready()) return;
    loaded = true;
    for (const auto& path : group->sirens)
    {
        Bass::Handle h = Bass::Load(path, true);
        if (!h) continue;
        if (g_Settings.echo) Bass::Echo(h, g_Settings.echoWet, g_Settings.echoFeedback, g_Settings.echoDelayMs);
        sirens.push_back(h);
    }
    horn = Bass::Load(group->horn, true);
    horn2 = Bass::Load(group->horn2, true);
    if (tone >= (int)sirens.size()) tone = 0;
}

// deixa os canais de acordo com o estado
void SirenAudio::Apply()
{
    if (!sirenOn && !hornOn && !horn2On && !loaded) return;
    EnsureLoaded();
    for (int i = 0; i < (int)sirens.size(); i++)
    {
        // a buzina pausa a sirene
        const bool want = !paused && sirenOn && !hornOn && !horn2On && i == tone;
        const bool is = Bass::IsPlaying(sirens[i]);
        if (want && !is) Bass::Play(sirens[i]);
        else if (!want && is) Bass::Pause(sirens[i]);
    }
    auto apply = [this](Bass::Handle h, bool on) {
        const bool want = !paused && on;
        const bool is = Bass::IsPlaying(h);
        if (want && !is) Bass::Play(h, !paused);
        else if (!want && is) Bass::Pause(h);
    };
    apply(horn, hornOn);
    apply(horn2, horn2On);
}

void SirenAudio::SetSiren(bool on) { sirenOn = on; Apply(); }

void SirenAudio::SetTone(int i)
{
    EnsureLoaded();
    if (sirens.empty()) return;
    tone = ((i % (int)sirens.size()) + (int)sirens.size()) % (int)sirens.size();
    Apply();
}

void SirenAudio::ChangeTone(int delta) { SetTone(tone + delta); }
void SirenAudio::SetHorn(bool on) { if (on != hornOn) { hornOn = on; Apply(); } }
void SirenAudio::SetHorn2(bool on) { if (on != horn2On) { horn2On = on; Apply(); } }

void SirenAudio::StopAll()
{
    sirenOn = hornOn = horn2On = false;
    randomTone = -2;
    randomTimer = 0;
    Apply();
}

void SirenAudio::SetVolume(float sirenVolume, float hornVolume)
{
    for (Bass::Handle h : sirens) Bass::Volume(h, sirenVolume);
    Bass::Volume(horn, hornVolume);
    Bass::Volume(horn2, hornVolume);
}

void SirenAudio::SetPaused(bool p)
{
    if (p == paused) return;
    paused = p;
    Apply();
}

void SirenAudio::UpdateRandomTone(int dt)
{
    if (!sirenOn && !hornOn) { randomTimer = 0; return; }
    randomTimer += dt;
    if (randomTimer < randomLimit) return;
    randomTimer = 0;

    if (randomTone == -2)
    {
        EnsureLoaded();
        if (sirens.empty()) return;
        randomTone = std::rand() % ((int)sirens.size() + (group->horn.empty() ? 0 : 1));
        if (randomTone == (int)sirens.size()) { randomTone = -1; SetHorn(true); }
        else SetTone(randomTone);
        randomLimit = 4000;
    }
    else
    {
        if (randomTone == -1) SetHorn(false);
        else SetTone(0);
        randomTone = -2;
        randomLimit = 10000;
    }
}

void SirenAudio::Unload()
{
    for (Bass::Handle h : sirens) Bass::Free(h);
    sirens.clear();
    Bass::Free(horn);
    Bass::Free(horn2);
    horn = horn2 = 0;
    loaded = false;
}

// ---------------- Radio ----------------

void PoliceRadio::Stop()
{
    Bass::Free(stream);
    stream = 0;
    playing = false;
}

void PoliceRadio::Select(int i)
{
    if (AudioLibrary::radios.empty()) return;
    const int n = (int)AudioLibrary::radios.size();
    index = ((i % n) + n) % n;
    const bool wasPlaying = playing;
    Stop();
    if (wasPlaying) Toggle();
}

void PoliceRadio::Toggle()
{
    if (playing) { Stop(); return; }
    if (AudioLibrary::radios.empty()) return;
    if (index >= (int)AudioLibrary::radios.size()) index = 0;
    stream = Bass::Load(AudioLibrary::radios[index], true);
    if (!stream) return;
    Bass::Play(stream, true);
    playing = true;
}

void PoliceRadio::Update(float volume, bool paused)
{
    if (!stream) return;
    Bass::Volume(stream, volume);
    if (paused && !wasPaused) Bass::Pause(stream);
    else if (!paused && wasPaused) Bass::Play(stream);
    wasPaused = paused;
}
