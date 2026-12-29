#pragma once

#include "LightGroups.h"
#include "VehiclePatternData.h"
#include "VehicleDummy.h"
#include "audio/SirenAudio.h"

// Contadores por quadro (limites de desempenho)
struct FrameBudget {
    int shadows = 0;
};

class Vehicle {
public:
    CVehicle* veh = nullptr;
    int poolIndex = 0;
    int model = -1;
    SirenAudio audio;

    Vehicle(CVehicle* vehicle, int index);
    ~Vehicle();

    void Update(int dt, FrameBudget& budget);
    void RenderBefore();
    void RenderAfter();
    void RestoreLeds();   // devolve o desenho original das pecas de LED

    bool HasLights() const { return LightGroups::Has(model); }
    bool IsPlayerVehicle() const;
    bool ReplacesHorn() const;   // com a sirene ligada, a buzina do jogo da lugar ao horn proprio
    void IgnoreGameHorn() { ignoreHornTime = 300; }   // a tecla foi usada num atalho do mod

    // luzes
    void SetLights(bool on, bool force = false);
    void ToggleSlot(int slot);
    bool SlotOn(int slot);
    bool SlotExists(int slot);
    bool AnyLightsOn();
    void NextPattern(int switchId);           // 0 = todos
    void NextPattern(LightGroup* group);
    void StepPatterns(int direction);         // todos os grupos: +1 proximo, -1 voltar
    void SyncPatterns();                      // reinicia todos juntos ("Comboio")

    // sirene
    bool SirenActive() const;
    void SetSiren(bool on);
    void Emergency(bool on);
    void AllOff();
    void StartPullFlash();

    GroupState* State(LightGroup* group);
    RwFrame* FindFrame(const std::string& name);
    CVector PointLocal(const LightGroup& g, int i);                    // posicao do ponto no veiculo
    CVector FollowDummy(const LightGroup& g, int i, CVector local);    // leva a posicao para o dummy
    std::vector<std::string> FrameNames();
    void ResetModelCache();
    void Forget(LightGroup* group);            // grupo excluido

private:
    std::map<LightGroup*, GroupState> states;
    std::map<std::string, RwFrame*> frames;
    RpClump* clump = nullptr;

    bool lightsRequested = false;
    bool prevSiren = false;
    bool hadDriver = false;
    bool lastGameSiren = false;
    int ignoreHornTime = 0;
    bool npcRolled = false;

    // abordagem
    int flashTime = -1;
    std::map<LightGroup*, bool> flashSaved;

    // cores dos LEDs 3D neste quadro (nome do atomic em minusculas)
    struct AtomicColor { CRGBA color; bool lit; };
    std::map<std::string, AtomicColor> atomicColors;

    // helicoptero: a troca do desenho fica fixa nas pecas, sem depender do evento de render
    bool PersistentLeds() const;
    void SyncPersistentLeds();
    std::vector<RpAtomic*> ledAtomics;   // pecas com o desenho trocado (entre RenderBefore e RenderAfter)

    struct Rotator { RwMatrix original; float angle = 0; int direction = 1; int axis = 2; int mode = 0; };
    std::map<RwFrame*, Rotator> rotators;

    std::vector<int> keepAlive;       // corona continua registrada apos apagar
    // coronas presas a um dummy: a posicao e refeita na hora de desenhar (guidao ja virado)
    struct Follower { unsigned id; RwFrame* frame; CVector base; };
    std::vector<Follower> followers;
    // dummy no espaco do veiculo, medido na matriz em que ele foi desenhado
    struct DummySpace { CVector right, up, at, pos; };
    std::map<RwFrame*, DummySpace> dummySpaces;
    void MeasureDummy(RwFrame* frame);
    RwFrame* DummyOf(const LightGroup& g, int i);
    CVector FromFrame(RwFrame* frame, CVector local) const;
    void UpdateFollowers();
    float shadowAngle = 0.0f;

    void SyncStates(LightGroupList& groups);
    void UpdateSirenState(int dt);
    void LogDummy(const char* stage);   // TEMPORARIO: diagnostico do "acompanhar dummy"
    void SyncGameHorn();
    void UpdatePullFlash(int dt);
    void UpdateGroup(LightGroup& group, GroupState& state, int dt);
    void UpdateRotators(LightGroupList& groups, int dt);
    void UpdateAtomicColors(LightGroupList& groups);
    void RenderCoronas(LightGroupList& groups, int dt);
    void RenderShadows(LightGroupList& groups, int dt, FrameBudget& budget);
    void RenderLights(LightGroupList& groups);
    float ViewMultiplier(eSirenDirection direction, const CVector& local) const;
    float RotatorMultiplier(const Point& point, const CVector& local);
    bool RotatorDirection(const Point& point, float& dx, float& dy);
};
