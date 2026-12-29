#include "pch.h"
#include "windows/UICommon.h"
#include "Keybinds.h"

namespace {
    bool positioned = false;
    bool controllerOpen = false;       // aberto pela tecla (com mouse)
    bool closedByUser = false;         // fechado enquanto "mostrar ao entrar"
    bool hornHeld[2] = {};
    float appear = 0.0f;

    bool Button(const char* label, bool active, ImU32 color, const ImVec2& size)
    {
        bool shown = active;
        if (active && g_Settings.controllerStrobe)
            shown = (GetTickCount() / (unsigned)Clamp(g_Settings.controllerStrobeMs, 10, 500)) % 2 == 0;
        if (!g_Settings.panelCustomColors) return Widgets::BigButton(label, shown, color, size);

        const ImU32 fill = Widgets::ToU32(shown ? g_Settings.panelActive : g_Settings.panelColor);
        ImGui::PushStyleColor(ImGuiCol_Button, fill);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, fill);
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, Widgets::ToU32(g_Settings.panelActive));
        ImGui::PushStyleColor(ImGuiCol_Border, Widgets::ToU32(g_Settings.panelOutline));
        ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 2.0f);
        const bool clicked = ImGui::Button(label, size);
        ImGui::PopStyleVar();
        ImGui::PopStyleColor(4);
        return clicked;
    }

    // radio de mao (igual ao mobile): janela sem fundo, arrastavel pelo corpo
    void DrawHandsetWindow(Vehicle& vehicle)
    {
        const ImVec2 display = ImGui::GetIO().DisplaySize;
        const ImVec2 size = WindowHandset::Size();
        if (!positioned || ImGui::GetFrameCount() < 3)
        {
            ImVec2 pos(display.x - size.x - 24, display.y - size.y - 8);
            if (g_Settings.controllerX >= 0)
                pos = ImVec2(std::max(0.0f, std::min(g_Settings.controllerX, display.x - size.x)),
                    std::max(0.0f, std::min(g_Settings.controllerY, display.y - size.y)));
            ImGui::SetNextWindowPos(pos);
            positioned = true;
        }
        ImGui::SetNextWindowSize(size);
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, appear);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, ImVec2(1, 1));
        const ImGuiWindowFlags fixed = g_Settings.handsetLocked ? ImGuiWindowFlags_NoMove : 0;
        if (ImGui::Begin("##handset", nullptr, fixed | ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground
            | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoSavedSettings))
        {
            if (!WindowHandset::Draw(vehicle, controllerOpen, hornHeld)) WindowController::Toggle();
            // arrastou: guarda a posicao e grava assim que soltar o botao do mouse
            static bool moved = false;
            if (controllerOpen && positioned && ImGui::GetFrameCount() > 3)   // positioned = false: mudou o tamanho
            {
                const ImVec2 pos = ImGui::GetWindowPos();
                if (pos.x != g_Settings.controllerX || pos.y != g_Settings.controllerY) moved = true;
                g_Settings.controllerX = pos.x;
                g_Settings.controllerY = pos.y;
            }
            if (moved && !ImGui::IsMouseDown(0))
            {
                moved = false;
                Config::SaveSettings();
            }
        }
        ImGui::End();
        ImGui::PopStyleVar(3);
    }

}

bool WindowController::HornHeld(int horn) { return hornHeld[horn]; }

void WindowController::Reposition() { positioned = false; }

bool WindowController::Visible()
{
    Vehicle* vehicle = Vehicles::Target();
    if (!g_Settings.controllerEnabled || !vehicle)
    {
        hornHeld[0] = hornHeld[1] = false;
        if (!vehicle)
        {
            closedByUser = false;
            controllerOpen = false;
            Menu::SetControllerCursor(false);
        }
        return false;
    }
    const bool automatic = g_Settings.controllerOnEnter && !closedByUser && Vehicles::Player()
        && (vehicle->HasLights() || vehicle->audio.Available());
    const bool visible = controllerOpen || automatic;
    if (!visible) { hornHeld[0] = hornHeld[1] = false; appear = 0.0f; }
    return visible;
}

void WindowController::Toggle()
{
    if (controllerOpen)
    {
        controllerOpen = false;
        closedByUser = g_Settings.controllerOnEnter;
        Menu::SetControllerCursor(WindowLightgroupMenu::Visible());
        Config::SaveSettings();
        return;
    }
    if (!Vehicles::Target())
    {
        TipMessage::Add(TR("Nenhuma viatura por perto", "No vehicle nearby"));
        return;
    }
    closedByUser = false;
    controllerOpen = true;
    Menu::SetControllerCursor(true);
}

void WindowController::Draw()
{
    hornHeld[0] = hornHeld[1] = false;
    Vehicle* vehicle = Vehicles::Target();
    if (!vehicle) return;

    appear = std::min(1.0f, appear + ImGui::GetIO().DeltaTime * 4.0f);

    const ImVec2 display = ImGui::GetIO().DisplaySize;
    if (g_Settings.controllerHandset)
    {
        DrawHandsetWindow(*vehicle);
        return;
    }
    const float scale = g_Settings.controllerScale;
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, appear);

    if (!positioned || ImGui::GetFrameCount() < 3)
    {
        if (g_Settings.controllerX >= 0)
            ImGui::SetNextWindowPos(ImVec2(std::min(g_Settings.controllerX, display.x - 80),
                std::min(g_Settings.controllerY, display.y - 60)));
        else
            ImGui::SetNextWindowPos(ImVec2(display.x - 24, display.y - 24), ImGuiCond_Always, ImVec2(1, 1));
        positioned = true;
    }

    if (ImGui::Begin("##controller", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_AlwaysAutoResize
        | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoCollapse))
    {
        ImGui::SetWindowFontScale(scale);
        const ImVec2 size(ImGui::GetFontSize() * 6.6f, ImGui::GetFontSize() * 2.3f);
        const float rowWidth = size.x * 3 + ImGui::GetStyle().ItemSpacing.x * 2;
        SirenAudio& audio = vehicle->audio;

        ImGui::PushFont(Menu::bold);
        ImGui::TextUnformatted("GIROFLEX");
        ImGui::PopFont();
        ImGui::SameLine();
        if (audio.Available())
            ImGui::TextDisabled("%d  |  %s %d", vehicle->model, TR("tom", "tone"), audio.tone + 1);
        else
            ImGui::TextDisabled("%d", vehicle->model);
        if (controllerOpen)
        {
            ImGui::SameLine(rowWidth - ImGui::GetFontSize());
            if (ImGui::SmallButton("X")) WindowController::Toggle();
        }

        const ImU32 blue = IM_COL32(40, 110, 235, 255), red = IM_COL32(215, 50, 62, 255),
            amber = IM_COL32(225, 150, 25, 255), green = IM_COL32(35, 160, 100, 255);
        const bool lights = vehicle->AnyLightsOn();
        const bool siren = vehicle->SirenActive();

        if (Button(TR("EMERGENCIA", "EMERGENCY"), lights && siren, red, size)) vehicle->Emergency(!(lights && siren));
        ImGui::SameLine();
        if (Button(TR("SIRENE", "SIREN"), siren, red, size)) vehicle->SetSiren(!siren);
        if (g_Settings.panelLightsButton)
        {
            ImGui::SameLine();
            if (Button("P.E", lights, blue, size))
            {
                vehicle->SetLights(!lights);
                if (lights) vehicle->SetSiren(false);
            }
        }

        Button(TR("BUZINA", "HORN"), audio.hornOn, amber, size);
        hornHeld[0] = ImGui::IsItemActive();
        ImGui::SameLine();
        Button(TR("BUZINA 2", "HORN 2"), audio.horn2On, amber, size);
        hornHeld[1] = ImGui::IsItemActive();
        ImGui::SameLine();
        if (Button("OFF", false, red, size)) vehicle->AllOff();

        ImGui::BeginDisabled(audio.ToneCount() < 2 && !audio.sirenOn);
        if (Button(TR("< TOM", "< TONE"), false, blue, size)) audio.ChangeTone(-1);
        ImGui::SameLine();
        if (Button(TR("TOM >", "TONE >"), false, blue, size)) audio.ChangeTone(1);
        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::BeginDisabled(!g_Settings.pullFlash);
        if (Button(TR("ABORDAGEM", "PULL OVER"), false, amber, size)) vehicle->StartPullFlash();
        ImGui::EndDisabled();

        if (Button("PATTERN 1", false, green, size)) vehicle->NextPattern(1);
        ImGui::SameLine();
        if (Button("PATTERN 2", false, green, size)) vehicle->NextPattern(2);
        ImGui::SameLine();
        if (Button(TR("COMBOIO", "SYNC"), false, green, size)) vehicle->SyncPatterns();

        // AUX: um botao por slot usado nesta viatura
        int column = 0;
        for (int slot = 0; slot < Clamp(g_Settings.panelSlots, 1, 20); slot++)
        {
            if (!vehicle->SlotExists(slot)) continue;
            if (column++ % 3) ImGui::SameLine();
            char label[16];
            std::snprintf(label, sizeof(label), "AUX %d", slot + 1);
            if (Button(label, vehicle->SlotOn(slot), blue, size)) vehicle->ToggleSlot(slot);
        }

        WindowEditingOptions::AutoPatternToggle();
        if (controllerOpen && ImGui::Button(TR("Controle de mao", "Handset controller")))
        {
            g_Settings.controllerHandset = true;
            positioned = false;
            Config::SaveSettings();
        }

        if (Vehicles::Player() && !AudioLibrary::radios.empty())
        {
            ImGui::Separator();
            if (ImGui::ArrowButton("radioPrev", ImGuiDir_Left)) PoliceRadio::Select(PoliceRadio::index - 1);
            ImGui::SameLine();
            if (ImGui::Button(PoliceRadio::playing ? TR("Parar radio", "Stop radio") : TR("Radio policial", "Police radio")))
                PoliceRadio::Toggle();
            ImGui::SameLine();
            if (ImGui::ArrowButton("radioNext", ImGuiDir_Right)) PoliceRadio::Select(PoliceRadio::index + 1);
            ImGui::SameLine();
            ImGui::TextDisabled("%d/%d", PoliceRadio::index + 1, (int)AudioLibrary::radios.size());
        }

        if (controllerOpen)
        {
            const ImVec2 pos = ImGui::GetWindowPos();
            if (ImGui::GetFrameCount() > 3) { g_Settings.controllerX = pos.x; g_Settings.controllerY = pos.y; }
        }
    }
    ImGui::End();
    ImGui::PopStyleVar();
}

void WindowController::Page()
{
    Settings& s = g_Settings;
    Widgets::Toggle(TR("Controlador na tela", "On-screen controller"), &s.controllerEnabled);
    Widgets::Toggle(TR("Mostrar ao entrar na viatura", "Show when entering the vehicle"), &s.controllerOnEnter);
    if (Widgets::Toggle(TR("Controle de mao (igual ao mobile)", "Handset (same as mobile)"), &s.controllerHandset))
        WindowController::Reposition();
    ImGui::SliderFloat(TR("Tamanho", "Size"), &s.controllerScale, 0.3f, 2.0f, "%.2f");
    Widgets::Toggle(TR("Botoes ativos piscam", "Active buttons strobe"), &s.controllerStrobe);
    ImGui::SliderInt(TR("Velocidade do pisca (ms)", "Strobe speed (ms)"), &s.controllerStrobeMs, 10, 100);
    if (ImGui::Button(TR("Voltar para o canto", "Reset position"))) s.controllerX = s.controllerY = -1.0f;
    Widgets::Toggle(TR("OFF desliga todas as luzes", "OFF turns every light off"), &s.offTurnsOffAll);
    ImGui::SliderFloat(TR("Controlar a pe ate (m)", "On-foot control range (m)"), &s.nearVehicleDist, 0.0f, 30.0f, "%.0f");

    Widgets::Section(TR("Abordagem", "Pull over flash"));
    Widgets::Toggle(TR("Botao ativo", "Button enabled"), &s.pullFlash);
    ImGui::SliderInt(TR("Vezes", "Times"), &s.pullTimes, 1, 3);
    ImGui::SliderInt(TR("Tempo aceso (ms)", "On time (ms)"), &s.pullOnMs, 100, 1000);
    ImGui::SliderInt(TR("Tempo apagado (ms)", "Off time (ms)"), &s.pullOffMs, 50, 1000);

    Widgets::Section(TR("Teclas do controlador", "Controller keys"));
    Widgets::KeyButton(TR("Abrir controlador", "Open controller"), &Keybinds::openController.key, &Keybinds::openController.mods);
    Widgets::KeyButton(TR("Sirene", "Siren"), &Keybinds::siren.key, &Keybinds::siren.mods);
    Widgets::KeyButton(TR("Buzina (segurar)", "Horn (hold)"), &Keybinds::horn.key, &Keybinds::horn.mods);
    Widgets::KeyButton(TR("Buzina 2 (segurar)", "Horn 2 (hold)"), &Keybinds::horn2.key, &Keybinds::horn2.mods);
    Widgets::KeyButton(TR("Proximo tom", "Next tone"), &Keybinds::nextTone.key, &Keybinds::nextTone.mods);
    Widgets::KeyButton(TR("Proximo pattern (todas as luzes)", "Next pattern (all lights)"), &Keybinds::patternNext.key, &Keybinds::patternNext.mods);
    Widgets::KeyButton(TR("Voltar pattern (todas as luzes)", "Previous pattern (all lights)"), &Keybinds::patternPrev.key, &Keybinds::patternPrev.mods);
    Widgets::KeyButton("Pattern 1", &Keybinds::pattern1.key, &Keybinds::pattern1.mods);
    Widgets::KeyButton("Pattern 2", &Keybinds::pattern2.key, &Keybinds::pattern2.mods);
}


bool WindowController::IsOpen() { return controllerOpen; }
