#pragma once

#include "pch.h"

// Acesso ao modelo 3D do veiculo (frames, atomics e materiais)
class VehicleDummy {
public:
    static std::vector<RpAtomic*> GetAtomics(CVehicle* vehicle);
    static std::vector<RpMaterial*> GetMaterials(RpGeometry* geometry);
    static void GetFrames(CVehicle* vehicle, std::map<std::string, RwFrame*>& out);  // nome em minusculas
    static std::string AtomicName(RpAtomic* atomic);                                // em minusculas

    // LEDs 3D: centro (pelos vertices) no espaco do veiculo
    static bool GetAtomicBounds(CVehicle* vehicle, RpAtomic* atomic, CVector& min, CVector& max,
                                std::vector<CVector>& vertices);
};
