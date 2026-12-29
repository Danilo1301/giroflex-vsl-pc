#include "pch.h"
#include "Vehicles.h"
#include "Settings.h"
#include "CPlayerPed.h"

std::map<CVehicle*, std::unique_ptr<Vehicle>> Vehicles::list;
unsigned Vehicles::lastTime = 0;
int Vehicles::yieldTimer = 0;
bool Vehicles::yieldActive = false;

Vehicle* Vehicles::Get(CVehicle* vehicle)
{
    auto it = list.find(vehicle);
    return it == list.end() ? nullptr : it->second.get();
}

Vehicle* Vehicles::Player()
{
    CVehicle* v = FindPlayerVehicle(0, false);
    return v ? Get(v) : nullptr;
}

Vehicle* Vehicles::Target()
{
    if (Vehicle* own = Player()) return own;
    CPed* ped = FindPlayerPed(0);
    if (!ped) return nullptr;

    Vehicle* best = nullptr;
    float bestDistance = g_Settings.nearVehicleDist * g_Settings.nearVehicleDist;
    const CVector p = ped->GetPosition();
    for (auto& pair : list)
    {
        if (!pair.second->HasLights()) continue;
        const CVector d = pair.first->GetPosition() - p;
        const float distance = d.x * d.x + d.y * d.y + d.z * d.z;
        if (distance < bestDistance) { bestDistance = distance; best = pair.second.get(); }
    }
    return best;
}

void Vehicles::Remove(CVehicle* vehicle)
{
    auto it = list.find(vehicle);
    if (it == list.end()) return;
    it->second->RestoreLeds();
    list.erase(it);
}

void Vehicles::Reset()
{
    for (auto& pair : list)
    {
        pair.second->RestoreLeds();
        pair.second->audio.Unload();
        pair.second->audio.Setup(nullptr);
        pair.second->ResetModelCache();
    }
}

void Vehicles::Clear() { list.clear(); }

void Vehicles::Forget(LightGroup* group)
{
    for (auto& pair : list) pair.second->Forget(group);
}

void Vehicles::SetPaused(bool paused)
{
    for (auto& pair : list) pair.second->audio.SetPaused(paused);
}

void Vehicles::Update()
{
    const unsigned now = CTimer::m_snTimeInMilliseconds;
    const int dt = lastTime && now > lastTime ? (int)std::min(now - lastTime, 200u) : 0;
    lastTime = now;

    auto pool = CPools::ms_pVehiclePool;
    if (!pool) return;

    // remove veiculos que nao existem mais
    std::set<CVehicle*> alive;
    FrameBudget budget;
    CVehicle* player = FindPlayerVehicle(0, false);

    for (int i = 0; i < pool->m_nSize; i++)
    {
        CVehicle* veh = pool->GetAt(i);
        if (!veh || !veh->m_pRwClump) continue;

        const int model = veh->m_nModelIndex;
        auto it = list.find(veh);
        if (it == list.end())
        {
            if (veh != player && !LightGroups::Has(model) && !AudioLibrary::ForModel(model, false)) continue;
            it = list.emplace(veh, std::make_unique<Vehicle>(veh, i)).first;
        }
        alive.insert(veh);
        it->second->Update(dt, budget);
    }

    for (auto it = list.begin(); it != list.end();)
    {
        if (alive.count(it->first)) ++it;
        else it = list.erase(it);
    }

    UpdateAudio(dt);
    UpdateNpcYield(dt);
}

void Vehicles::UpdateAudio(int dt)
{
    const bool enabled = g_Settings.audioEnabled;
    CPed* ped = FindPlayerPed(0);
    CVehicle* player = FindPlayerVehicle(0, false);
    CVehicle* lastPlayer = FindPlayerVehicle(0, true);
    const CVector camera = TheCamera.GetPosition();

    // reducao em primeira pessoa
    float reduce = 1.0f;
    if (g_Settings.sirenReduceMode > 0 && (player || g_Settings.sirenReduceMode == 2))
    {
        const int mode = TheCamera.m_aCams[TheCamera.m_nActiveCam].m_nMode;
        bool first = mode == 16 || mode == 34 || mode == 41 || mode == 42 || mode == 45;
        if (!first && ped)
        {
            const CVector d = ped->GetPosition() - camera;
            first = d.x * d.x + d.y * d.y + d.z * d.z < 1.0f;
        }
        if (first) reduce = Clamp(g_Settings.sirenReduceVolume / 200.0f, 0.0f, 1.0f);
    }

    for (auto& pair : list)
    {
        CVehicle* veh = pair.first;
        SirenAudio& audio = pair.second->audio;
        if (!audio.Available()) continue;
        if (!enabled) { audio.StopAll(); continue; }

        audio.SetPaused(false);
        if (g_Settings.npcToneChange && veh != player && veh != lastPlayer && veh->m_pDriver)
            audio.UpdateRandomTone(dt);

        const CVector d = veh->GetPosition() - camera;
        const float distance = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
        float mult = Clamp(1.0f - distance / (float)g_Settings.sirenMaxDistance, 0.0f, 1.0f) * reduce;
        if (g_Settings.fixLoudSounds && veh != player)
        {
            if (distance < 2.0f) mult *= 0.05f;
            else if (distance < 5.0f) mult *= distance / 5.0f;
        }
        audio.SetVolume(g_Settings.volumeSirens * mult, g_Settings.volumeHorn * mult);
    }

    PoliceRadio::Update(enabled && player ? g_Settings.volumeRadio : 0.0f, false);
}

// NPCs dao passagem quando a sirene/buzina do mod esta tocando na viatura do jogador
void Vehicles::UpdateNpcYield(int dt)
{
    Vehicle* v = g_Settings.npcYield ? Player() : nullptr;
    const bool active = v && v->veh->m_pDriver && (v->HasLights() || v->audio.Available())
        && (v->audio.sirenOn || v->audio.hornOn || v->audio.horn2On);

    if (!active) { yieldActive = false; return; }

    if (!yieldActive)
    {
        yieldActive = true;
        yieldTimer = 0;
        CCarAI::MakeWayForCarWithSiren(v->veh);
        return;
    }
    if (g_Settings.npcYieldIntervalMs <= 0) return;
    yieldTimer += dt;
    if (yieldTimer >= g_Settings.npcYieldIntervalMs)
    {
        yieldTimer = 0;
        CCarAI::MakeWayForCarWithSiren(v->veh);
    }
}
