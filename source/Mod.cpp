#include "pch.h"
#include "Mod.h"

#include "CMenuManager.h"

#include "Config.h"
#include "EditorState.h"
#include "OriginalLights.h"
#include "Textures.h"
#include "Vehicles.h"
#include "input/Input.h"
#include "localization/Localization.h"
#include "menu/Menu.h"
#include "windows/UICommon.h"

bool Mod::initialized = false;
bool Mod::reloadRequested = false;

namespace {
    bool lockedPlayer = false;
    bool hotkeyHorn = false;
    bool hotkeyHorn2 = false;
    int gameHornTime = 0;
    unsigned lastTime = 0;

    void LockPlayer()
    {
        CPad* pad = CPad::GetPad(0);
        if (!pad) return;
        const bool want = Menu::open && g_Settings.lockPlayer;
        if (want)
        {
            if (!lockedPlayer && pad->DisablePlayerControls) return;   // o jogo ja travou
            pad->DisablePlayerControls |= 1;
            lockedPlayer = true;
        }
        else if (lockedPlayer)
        {
            pad->DisablePlayerControls &= ~1;
            lockedPlayer = false;
        }
    }
}

void Mod::Init()
{
    if (initialized) return;
    initialized = true;

    Log::Open(PLUGIN_PATH("GiroflexVSL.log"));
    LOG("Vehicle Siren Lights " << Version());

    Config::Load();
    Textures::Load();
    if (Bass::Init(RsGlobal.ps ? RsGlobal.ps->window : nullptr)) AudioLibrary::Load();
    OriginalLights::Sync();
}

void Mod::Reload()
{
    reloadRequested = false;
    WindowMain::OnConfigReload();
    Vehicles::Reset();
    PoliceRadio::Stop();
    Config::Load();
    Textures::LoadImages();
    if (Bass::Ready()) AudioLibrary::Load();
    if (Config::lastError.empty()) TipMessage::Add(TR("Arquivos recarregados", "Files reloaded"));
    else TipMessage::Add(Config::lastError, true);
}

void Mod::Update()
{
    if (!initialized) return;

    HandleKeys();
    if (Menu::open && !FindPlayerVehicle(0, false)) Menu::SetOpen(false);   // saiu ou foi tirado do veiculo
    if (reloadRequested) Reload();
    LockPlayer();
    OriginalLights::Sync();
    Textures::SyncOriginals();
    Vehicles::Update();
}

void Mod::HandleKeys()
{
    const unsigned now = CTimer::m_snTimeInMilliseconds;
    const int dt = lastTime && now > lastTime ? (int)std::min(now - lastTime, 200u) : 0;
    lastTime = now;

    const bool focused = RsGlobal.ps && GetForegroundWindow() == RsGlobal.ps->window;
    Input::Update(focused);

    const bool typing = Menu::WantsTextInput();
    Settings& s = g_Settings;

    if (!typing)
    {
        if (Input::Hotkey(Keybinds::openMenu.key, Keybinds::openMenu.mods))
        {
            if (Menu::open || FindPlayerVehicle(0, false)) Menu::SetOpen(!Menu::open);
            else TipMessage::Add(TR("Entre em um ve\u00edculo", "Get in a vehicle"), true);
        }
        else if (Menu::open && Input::Pressed(VK_ESCAPE)) Menu::SetOpen(false);
        if (Input::Hotkey(Keybinds::openController.key, Keybinds::openController.mods)) WindowController::Toggle();
        if (Input::Hotkey(Keybinds::reloadConfig.key, Keybinds::reloadConfig.mods)) reloadRequested = true;
        if (Input::Hotkey(Keybinds::toggleDebug.key, Keybinds::toggleDebug.mods))
        {
            g_Editor.debug = !g_Editor.debug;
            TipMessage::Add(g_Editor.debug ? "Debug ON" : "Debug OFF");
        }
    }

    Vehicle* target = Vehicles::Target();
    Vehicle* own = Vehicles::Player();
    hotkeyHorn = hotkeyHorn2 = false;
    bool toneKey = false;   // segurando o atalho de trocar o tom (ou a tecla dele, depois de soltar o Ctrl)
    static bool toneCombo = false;

    if (target && !typing)
    {
        // + / -: muda o pattern de todas as luzes (teclado principal ou numerico)
        auto tapped = [](int key, int mods, int standard, int numpad) {
            const bool isStandard = key == standard && mods == 0;
            if (Input::Pressed(key) && (isStandard ? (Input::Mods() & ~2) : Input::Mods()) == mods) return true;
            return isStandard && Input::Pressed(numpad) && Input::Mods() == 0;
        };
        if (tapped(Keybinds::patternNext.key, Keybinds::patternNext.mods, VK_OEM_PLUS, VK_ADD)) target->StepPatterns(1);
        if (tapped(Keybinds::patternPrev.key, Keybinds::patternPrev.mods, VK_OEM_MINUS, VK_SUBTRACT)) target->StepPatterns(-1);

        if (Input::Hotkey(Keybinds::toggleLights.key, Keybinds::toggleLights.mods)) target->SetLights(!target->AnyLightsOn());

        if (target->HasLights())
        {
            for (auto& g : LightGroups::Get(target->model))
                if (Input::Hotkey(g->keybind.key, g->keybind.Mods()))
                {
                    WindowLightgroupMenu::Toggle(g.get());
                    break;
                }
        }
    }

    if (own && !typing)
    {
        SirenAudio& audio = own->audio;
        if (Input::Hotkey(Keybinds::siren.key, Keybinds::siren.mods)) own->SetSiren(!own->SirenActive());
        if (Input::Hotkey(Keybinds::nextTone.key, Keybinds::nextTone.mods))
        {
            audio.ChangeTone(1);
            toneCombo = true;
        }
        if (!Input::Down(Keybinds::nextTone.key)) toneCombo = false;
        toneKey = toneCombo;
        if (toneKey) own->IgnoreGameHorn();
        if (Input::Hotkey(Keybinds::pattern1.key, Keybinds::pattern1.mods)) own->NextPattern(1);
        if (Input::Hotkey(Keybinds::pattern2.key, Keybinds::pattern2.mods)) own->NextPattern(2);
        hotkeyHorn = Input::Held(Keybinds::horn.key, Keybinds::horn.mods);
        hotkeyHorn2 = Input::Held(Keybinds::horn2.key, Keybinds::horn2.mods);
    }

    if (target)
    {
        // buzina do jogo = buzina da viatura so com a sirene ligada
        CPad* pad = CPad::GetPad(0);
        const bool replaces = own && own == target && own->ReplacesHorn();
        if (own && own == target && own->audio.sirenOn && !toneKey && pad && pad->GetHorn()) gameHornTime += dt;
        else gameHornTime = 0;

        // viatura com sirene: um toque curto liga/desliga a sirene, por isso espera um pouco
        const bool gameHorn = gameHornTime > 100 || (replaces && gameHornTime > 0 && !own->veh->UsesSiren());
        target->audio.SetHorn(hotkeyHorn || WindowController::HornHeld(0) || gameHorn);
        target->audio.SetHorn2(hotkeyHorn2 || WindowController::HornHeld(1));
    }
}

void Mod::Pause()
{
    if (!initialized) return;
    Vehicles::SetPaused(true);
    PoliceRadio::Update(g_Settings.volumeRadio, true);
}

void Mod::Draw()
{
    if (!initialized) return;
    Menu::Render();
}

void Mod::Shutdown()
{
    if (!initialized) return;
    initialized = false;
    Menu::SetOpen(false);   // fechou o jogo com o menu aberto: salva
    Menu::Shutdown();
    Vehicles::Clear();
    AudioLibrary::Shutdown();
    Textures::Unload();
}

// ------------------------------------------------------------------ ponto de entrada

class VehicleSirenLights {
public:
    VehicleSirenLights()
    {
        using namespace plugin;

        Events::initRwEvent += [] { Mod::Init(); };
        Events::processScriptsEvent += [] { Mod::Update(); };
        Events::drawAfterFadeEvent += [] { Mod::Draw(); };
        Events::vehicleRenderEvent.before += [](CVehicle* vehicle) {
            if (Vehicle* v = Vehicles::Get(vehicle)) v->RenderBefore();
        };
        Events::vehicleRenderEvent.after += [](CVehicle* vehicle) {
            if (Vehicle* v = Vehicles::Get(vehicle)) v->RenderAfter();
        };
        Events::vehicleDtorEvent.before += [](CVehicle* vehicle) { Vehicles::Remove(vehicle); };
        Events::drawMenuBackgroundEvent += [] { Mod::Pause(); };
        Events::onPauseAllSounds += [] { Mod::Pause(); };
        Events::d3dLostEvent += [] { Menu::OnDeviceLost(); };
        Events::d3dResetEvent += [] { Menu::OnDeviceReset(); };
        Events::shutdownRwEvent += [] { Mod::Shutdown(); };
    }
} vehicleSirenLightsPlugin;
