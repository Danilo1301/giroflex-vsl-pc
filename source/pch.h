#pragma once

#include "plugin.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "CBike.h"
#include "CCamera.h"
#include "CCarAI.h"
#include "CCoronas.h"
#include "CPad.h"
#include "CPointLights.h"
#include "CPools.h"
#include "CScene.h"
#include "CShadows.h"
#include "CTimer.h"
#include "CTxdStore.h"
#include "CSprite.h"
#include "CSprite2d.h"
#include "CVehicle.h"
#include "extensions/ScriptCommands.h"

// o windows.h do MSVC define min/max como macros
#ifdef min
#undef min
#endif
#ifdef max
#undef max
#endif

#include "json/json.h"
#include "log/Log.h"

constexpr float PI_F = 3.14159265358979f;

template <class T> inline T Clamp(T v, T lo, T hi) { return v < lo ? lo : (v > hi ? hi : v); }

inline std::string Lower(std::string s)
{
    for (auto& c : s) c = (char)std::tolower((unsigned char)c);
    return s;
}

inline bool SameText(const std::string& a, const std::string& b)
{
    return a.size() == b.size() && Lower(a) == Lower(b);
}

// Nome do node (frame) do modelo: funcao do proprio jogo (SA 1.0 US)
inline std::string FrameName(RwFrame* frame)
{
    if (!frame) return "";
    const char* name = plugin::CallAndReturn<const char*, 0x72FB30, RwFrame*>(frame);
    return name ? std::string(name) : std::string();
}

// espaco do veiculo (x = direita, y = frente, z = cima) -> mundo
// matriz com que o veiculo e desenhado: moto e bicicleta deitam na curva (lean)
inline const CMatrix* VehicleMatrix(CVehicle* veh)
{
    if (veh->m_matrix && (veh->m_nVehicleSubClass == VEHICLE_BIKE || veh->m_nVehicleSubClass == VEHICLE_BMX))
    {
        CBike* bike = static_cast<CBike*>(veh);
        bike->CalculateLeanMatrix();
        return &bike->m_mLeanMatrix;
    }
    return veh->m_matrix;
}

inline CVector ToWorld(CVehicle* veh, const CVector& o)
{
    const CMatrix* m = VehicleMatrix(veh);
    if (!m) return veh->m_placement.m_vPosn;
    return CVector(
        m->pos.x + m->right.x * o.x + m->up.x * o.y + m->at.x * o.z,
        m->pos.y + m->right.y * o.x + m->up.y * o.y + m->at.y * o.z,
        m->pos.z + m->right.z * o.x + m->up.z * o.y + m->at.z * o.z);
}

inline CRGBA ScaleColor(CRGBA c, float f, bool alpha = false)
{
    f = Clamp(f, 0.0f, 1.0f);
    c.r = (unsigned char)(c.r * f);
    c.g = (unsigned char)(c.g * f);
    c.b = (unsigned char)(c.b * f);
    if (alpha) c.a = (unsigned char)(c.a * f);
    return c;
}

inline unsigned char ByteOf(int base, float mult) { return (unsigned char)Clamp((int)(base * mult), 0, 255); }
