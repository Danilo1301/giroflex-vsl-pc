#include "pch.h"
#include "windows/UICommon.h"
#include "Mod.h"

void WindowSound::Page(Vehicle* vehicle)
{
    Settings& s = g_Settings;

    if (!Bass::Ready())
        ImGui::TextWrapped("%s", TR("bass.dll nao carregada: os audios personalizados estao desativados "
            "(a sirene original do jogo continua funcionando).",
            "bass.dll not loaded: custom audio disabled (the original game siren still works)."));

    Widgets::Toggle(TR("Audios personalizados", "Custom audio"), &s.audioEnabled);
    Widgets::Toggle(TR("Substituir a sirene original", "Replace the original siren"), &s.replaceGameSiren);
    Widgets::Toggle(TR("Com sirene: calar a buzina original", "Siren on: mute the original horn"), &s.replaceGameHorn);

    if (vehicle)
    {
        Widgets::Section(TR("Viatura atual", "Current vehicle"));
        SirenAudio& audio = vehicle->audio;
        if (!audio.Available())
            ImGui::TextWrapped("%s", TR("Sem grupo de sirene para este modelo (data/audios/vehicles).",
                "No siren group for this model (data/audios/vehicles)."));
        else
        {
            for (int i = 0; i < audio.ToneCount(); i++)
            {
                if (i) ImGui::SameLine();
                char label[24];
                std::snprintf(label, sizeof(label), "%s %d", TR("Tom", "Tone"), i + 1);
                if (Widgets::BigButton(label, audio.tone == i, ImGui::GetColorU32(ImGuiCol_CheckMark), ImVec2(0, 0)))
                    audio.SetTone(i);
            }
            if (ImGui::Button(TR("Testar sirene", "Test siren"))) vehicle->SetSiren(!vehicle->SirenActive());
        }
    }

    Widgets::Section(TR("Volumes", "Volumes"));
    ImGui::SliderFloat(TR("Sirenes", "Sirens"), &s.volumeSirens, 0.0f, 3.0f, "%.2f");
    ImGui::SliderFloat(TR("Buzinas", "Horns"), &s.volumeHorn, 0.0f, 3.0f, "%.2f");
    ImGui::SliderFloat("Radio", &s.volumeRadio, 0.0f, 5.0f, "%.2f");
    ImGui::SliderInt(TR("Distancia maxima (m)", "Max distance (m)"), &s.sirenMaxDistance, 100, 800);
    Widgets::Toggle(TR("Corrigir som alto perto da camera", "Fix loud sounds near the camera"), &s.fixLoudSounds);

    Widgets::Section(TR("Primeira pessoa", "First person"));
    Widgets::Choice(TR("Reduzir sirene", "Reduce siren"), &s.sirenReduceMode,
        { TR("Desligado", "Off"), TR("Dentro do veiculo", "Inside vehicle"), TR("Tambem a pe", "Also on foot") });
    ImGui::SliderInt(TR("Volume em 1a pessoa (200 = normal)", "1st person volume (200 = normal)"),
        &s.sirenReduceVolume, 0, 200);

    Widgets::Section(TR("Eco", "Echo"));
    bool changed = false;
    changed |= Widgets::Toggle(TR("Eco nas sirenes", "Siren echo"), &s.echo);
    changed |= ImGui::SliderFloat("Wet/Dry", &s.echoWet, 0.0f, 100.0f, "%.0f");
    changed |= ImGui::SliderFloat("Feedback", &s.echoFeedback, 0.0f, 100.0f, "%.0f");
    changed |= ImGui::SliderFloat("Delay (ms)", &s.echoDelayMs, 20.0f, 500.0f, "%.0f");
    if (changed) ImGui::SetItemTooltip("%s", TR("Recarregue para aplicar", "Reload to apply"));
    if (ImGui::Button(TR("Recarregar audios", "Reload audio"))) Mod::RequestReload();

    Widgets::Section(TR("Comportamento", "Behaviour"));
    Widgets::Toggle(TR("Desligar sirene ao sair da viatura", "Turn off siren when leaving"), &s.turnOffSirenOnExit);
    Widgets::Toggle(TR("NPCs trocam de tom", "NPCs change tones"), &s.npcToneChange);

    if (!AudioLibrary::radios.empty())
    {
        Widgets::Section(TR("Radio policial", "Police radio"));
        for (int i = 0; i < (int)AudioLibrary::radios.size(); i++)
        {
            ImGui::PushID(i);
            const std::string name = AudioLibrary::radios[i].stem().string();
            if (ImGui::Selectable(name.c_str(), PoliceRadio::playing && PoliceRadio::index == i))
            {
                PoliceRadio::Stop();
                PoliceRadio::index = i;
                PoliceRadio::Toggle();
            }
            ImGui::PopID();
        }
        if (ImGui::Button(TR("Parar", "Stop"))) PoliceRadio::Stop();
    }
}

