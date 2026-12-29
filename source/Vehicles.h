#pragma once

#include "Vehicle.h"

class Vehicles {
public:
    static std::map<CVehicle*, std::unique_ptr<Vehicle>> list;

    static void Update();                    // a cada quadro do jogo
    static void SetPaused(bool paused);
    static void Remove(CVehicle* vehicle);
    static void Reset();                     // depois de recarregar as configuracoes
    static void Clear();
    static void Forget(LightGroup* group);

    static Vehicle* Get(CVehicle* vehicle);
    static Vehicle* Player();                // viatura em que o jogador esta
    static Vehicle* Target();                // ou a viatura mais proxima a pe

private:
    static unsigned lastTime;
    static int yieldTimer;
    static bool yieldActive;
    static void UpdateAudio(int dt);
    static void UpdateNpcYield(int dt);
};
