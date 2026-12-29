#include "pch.h"
#include "OriginalLights.h"

#include "LightGroups.h"
#include "Settings.h"

namespace {
    bool Hide(CVehicle* vehicle)
    {
        if (!g_Settings.disableOriginalLights) return false;
        return !g_Settings.originalLightsOnlyModded || LightGroups::Has(vehicle->m_nModelIndex);
    }

    // ---- 1) bloco do giroflex original dentro do CAutomobile::PreRender ----
    // Em 0x6AB350 o jogo testa o modelo (22 bytes) e, se for viatura, desenha as coronas (simples e
    // duplas), a luz no ambiente e o reflexo no chao. Pulando para 0x6ABC71 nada disso e desenhado.
    // Vale tambem para quem usa o PreRender do carro (heli, aviao, monster, quadriciclo).
    const unsigned GATE = 0x6AB350;
    unsigned gateDraw = 0x6AB366;
    unsigned gateSkip = 0x6ABC71;
    unsigned gateChain = 0;          // desvio que outro mod ja tenha posto aqui
    unsigned char gateHide = 0;

    void __cdecl CheckGate(CVehicle* vehicle) { gateHide = Hide(vehicle) ? 1 : 0; }

    __declspec(naked) void Gate()
    {
        __asm {
            pushad
            push esi
            call CheckGate
            add esp, 4
            popad
            cmp gateHide, 0
            jne skip
            cmp gateChain, 0
            jne chain
            movsx eax, word ptr [esi + 22h]     // modelo
            lea edi, [eax - 197h]               // 407 = primeiro modelo com giroflex
            cmp edi, 0C0h
            ja skip
            jmp dword ptr [gateDraw]
        chain:
            jmp dword ptr [gateChain]
        skip:
            jmp dword ptr [gateSkip]
        }
    }

    bool InstallGate()
    {
        if (plugin::patch::GetUInt(GATE) != 0x2246BF0F)      // movsx eax, word ptr [esi+22h]
        {
            if (plugin::patch::GetUChar(GATE) != 0xE9) return false;
            gateChain = GATE + 5 + plugin::patch::GetUInt(GATE + 1);
        }
        plugin::patch::RedirectJump(GATE, reinterpret_cast<void*>(&Gate));
        return true;
    }

    // ---- 2) como no mobile: apaga a flag da sirene so durante o PreRender ----
    // Cobre o que nao passa pelo bloco acima (moto da policia, lancha). Som e IA nao mudam.
    typedef void(__thiscall* PreRenderFn)(CVehicle*);

    template <int N>
    struct PreRenderHook {
        static inline PreRenderFn previous = nullptr;

        static void __fastcall Call(CVehicle* vehicle, void*)
        {
            const bool hide = vehicle->bSirenOrAlarm && Hide(vehicle);
            if (hide) vehicle->bSirenOrAlarm = false;
            previous(vehicle);
            if (hide) vehicle->bSirenOrAlarm = true;
        }

        // Envolve o que estiver na tabela virtual, mesmo que outro mod ja tenha trocado.
        // index e descoberto na primeira tabela que ainda tem a funcao do jogo.
        static bool Install(int table, unsigned gameFunction, int& index)
        {
            for (int i = 0; i < 66; i++)
                if (plugin::patch::GetUInt(table + i * 4) == gameFunction) { index = i; break; }
            const int slot = table + index * 4;
            const unsigned current = plugin::patch::GetUInt(slot);
            if (current < 0x10000) return false;
            previous = reinterpret_cast<PreRenderFn>(current);
            plugin::patch::SetPointer(slot, reinterpret_cast<void*>(&Call));
            return true;
        }
    };
}

void OriginalLights::Sync()
{
    static bool installed = false;
    if (installed) return;   // as opcoes sao lidas na hora, nao precisa reaplicar
    installed = true;

    const bool gate = InstallGate();
    int index = 17;          // posicao do PreRender na tabela virtual
    const bool car = PreRenderHook<0>::Install(0x871120, 0x6AAB50, index);    // CAutomobile
    const bool bike = PreRenderHook<1>::Install(0x871360, 0x6BD090, index);   // CBike
    const bool heli = PreRenderHook<2>::Install(0x871680, 0x6C5420, index);   // CHeli
    const bool plane = PreRenderHook<3>::Install(0x871948, 0x6C94A0, index);  // CPlane
    const bool boat = PreRenderHook<4>::Install(0x8721A0, 0x6F1180, index);   // CBoat
    LOG("Luzes originais: bloco da sirene " << (gate ? (gateChain ? "ok (outro mod)" : "ok") : "nao reconhecido")
        << ", carro " << car << ", moto " << bike << ", heli " << heli << ", aviao " << plane << ", barco " << boat);
}
