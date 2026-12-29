#include "pch.h"
#include "Menu.h"
#include "menu/PositionEditor.h"

#include "CMenuManager.h"
#include "extensions/Screen.h"
#include "imgui_impl_dx9.h"
#include "imgui_impl_win32.h"

#include "Config.h"
#include "EditorState.h"
#include "localization/Localization.h"
#include "windows/UICommon.h"
#include "windows/mobile/MobileUI.h"

#include <d3d9.h>
#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

bool Menu::open = false;
bool Menu::controllerCursor = false;
bool Menu::initialized = false;
bool Menu::captured = false;
bool Menu::reloadFonts = false;
ImFont* Menu::bold = nullptr;
ImFont* Menu::big = nullptr;
ImFont* Menu::mobile = nullptr;

namespace {
    WNDPROC originalWndProc = nullptr;
    HWND gameWindow = nullptr;


    // O jogo usa o mouse pelo DirectInput em modo exclusivo: o cursor do Windows fica parado
    // e as mensagens de mouse nao chegam. Por isso o menu tem o proprio cursor, movido pelos
    // deslocamentos lidos do dispositivo do jogo.
    struct Pointer {
        float x = -1.0f, y = -1.0f;
        POINT system = {};
        bool haveSystem = false;
        int wheel = 0;            // roda recebida por mensagem (reserva)
    } pointer;

    bool ReadDevice(DIMOUSESTATE2& state)
    {
        if (!RsGlobal.ps || !RsGlobal.ps->diMouse) return false;
        auto* device = static_cast<IDirectInputDevice8A*>(RsGlobal.ps->diMouse);
        DWORD size = sizeof(DIMOUSESTATE2);
        auto read = [&] {
            std::memset(&state, 0, sizeof(state));
            return device->GetDeviceState(size, &state);
        };
        HRESULT hr = read();
        if (hr == DIERR_INPUTLOST || hr == DIERR_NOTACQUIRED) { device->Acquire(); hr = read(); }
        if (hr == DIERR_INVALIDPARAM) { size = sizeof(DIMOUSESTATE); hr = read(); }
        return SUCCEEDED(hr);
    }

    void FeedMouse(ImGuiIO& io)
    {
        DIMOUSESTATE2 state = {};
        const bool device = ReadDevice(state);
        const ImVec2 size = io.DisplaySize;

        // em janela o cursor do Windows se move: nesse caso ele manda
        bool systemMoved = false;
        POINT p;
        if (GetCursorPos(&p) && ScreenToClient(gameWindow, &p))
        {
            systemMoved = pointer.haveSystem && (p.x != pointer.system.x || p.y != pointer.system.y)
                && p.x >= 0 && p.y >= 0 && p.x < size.x && p.y < size.y;
            pointer.system = p;
            pointer.haveSystem = true;
        }

        if (pointer.x < 0.0f) { pointer.x = size.x * 0.5f; pointer.y = size.y * 0.5f; }
        if (systemMoved)
        {
            pointer.x = (float)p.x;
            pointer.y = (float)p.y;
        }
        else if (device)
        {
            pointer.x += state.lX * g_Settings.mouseSpeed;
            pointer.y += state.lY * g_Settings.mouseSpeed;
        }
        pointer.x = Clamp(pointer.x, 0.0f, std::max(size.x - 1.0f, 0.0f));
        pointer.y = Clamp(pointer.y, 0.0f, std::max(size.y - 1.0f, 0.0f));
        io.AddMousePosEvent(pointer.x, pointer.y);

        static const int keys[3] = { VK_LBUTTON, VK_RBUTTON, VK_MBUTTON };
        for (int i = 0; i < 3; i++)
            io.AddMouseButtonEvent(i, (device && (state.rgbButtons[i] & 0x80)) || (GetAsyncKeyState(keys[i]) & 0x8000));

        const int wheel = device && state.lZ ? (int)state.lZ : pointer.wheel;
        pointer.wheel = 0;
        if (wheel) io.AddMouseWheelEvent(0.0f, (float)wheel / WHEEL_DELTA);
    }

    LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
    {
        if (ImGui::GetCurrentContext() && (Menu::open || Menu::controllerCursor))
        {
            // mouse vem de FeedMouse; aqui so o teclado e o resto
            if (msg == WM_MOUSEWHEEL) pointer.wheel += GET_WHEEL_DELTA_WPARAM(wParam);
            if (!(msg >= WM_MOUSEFIRST && msg <= WM_MOUSELAST))
                ImGui_ImplWin32_WndProcHandler(hwnd, msg, wParam, lParam);
            if (ImGui::GetIO().WantTextInput && (msg == WM_KEYDOWN || msg == WM_KEYUP || msg == WM_CHAR))
            {
                plugin::Call<0x53F1E0>();   // CPad::ClearKeyboardHistory
                if (msg != WM_KEYUP) return 1;
            }
        }
        return CallWindowProcA(originalWndProc, hwnd, msg, wParam, lParam);
    }

    // bytes originais do jogo, para devolver o mouse exatamente como estava
    struct Patch {
        unsigned address;
        unsigned char bytes[5];
        unsigned char original[5];
        int size;
        bool saved;
    };
    Patch patches[] = {
        { 0x6194A0, { 0xC3 }, {}, 1, false },                             // psSetMousePos: nao recentraliza
        { 0x541DD7, { 0x90, 0x90, 0x90, 0x90, 0x90 }, {}, 5, false },     // nao chama CPad::UpdateMouse
        { 0x4EB731, { 0xEB }, {}, 1, false },                             // radio: ignora roda/botoes
        { 0x4EB75A, { 0xEB }, {}, 1, false },
    };

    void PatchMouse(bool enable)
    {
        for (Patch& p : patches)
        {
            if (enable)
            {
                plugin::patch::GetRaw(p.address, p.original, p.size);
                p.saved = true;
                plugin::patch::SetRaw(p.address, p.bytes, p.size);
            }
            else if (p.saved)
            {
                plugin::patch::SetRaw(p.address, p.original, p.size);
                p.saved = false;
            }
        }
        CPad::UpdatePads();
        CPad::NewMouseControllerState.x = 0.0f;
        CPad::NewMouseControllerState.y = 0.0f;
        CPad::ClearMouseHistory();
        if (CPad* pad = CPad::GetPad(0))
        {
            pad->NewState.DPadUp = pad->OldState.DPadUp = 0;
            pad->NewState.DPadDown = pad->OldState.DPadDown = 0;
        }
    }
}

float Menu::Scale()
{
    const float screen = plugin::screen::GetScreenHeight();
    return g_Settings.uiScale * Clamp(screen / 900.0f, 0.8f, 2.0f);
}

void Menu::LoadFonts()
{
    ImGuiIO& io = ImGui::GetIO();
    io.Fonts->Clear();

    char windows[MAX_PATH] = {};
    GetWindowsDirectoryA(windows, MAX_PATH);
    const std::string fonts = std::string(windows) + "\\Fonts\\";
    const float size = std::floor(17.0f * Scale());

    auto load = [&](const char* file, float px) -> ImFont* {
        std::error_code ec;
        const std::string path = fonts + file;
        if (!std::filesystem::exists(path, ec)) return nullptr;
        return io.Fonts->AddFontFromFileTTF(path.c_str(), px);
    };

    ImFont* regular = load("segoeui.ttf", size);
    if (!regular)
    {
        ImFontConfig config;
        config.SizePixels = size;
        regular = io.Fonts->AddFontDefault(&config);
    }
    bold = load("segoeuib.ttf", size);
    big = load("segoeuib.ttf", std::floor(size * 1.45f));
    if (!bold) bold = regular;
    if (!big) big = bold;
    mobile = load("segoeuib.ttf", std::floor(16.0f * Mobile::Unit()));
    if (!mobile) mobile = bold;
    io.FontDefault = regular;
}

void Menu::ApplyTheme()
{
    ImGuiStyle& style = ImGui::GetStyle();
    style = ImGuiStyle();

    style.WindowRounding = 12.0f;
    style.ChildRounding = 10.0f;
    style.FrameRounding = 7.0f;
    style.PopupRounding = 8.0f;
    style.GrabRounding = 7.0f;
    style.TabRounding = 7.0f;
    style.ScrollbarRounding = 8.0f;
    style.WindowBorderSize = 1.0f;
    style.ChildBorderSize = 1.0f;
    style.FrameBorderSize = 0.0f;
    style.WindowPadding = ImVec2(14, 12);
    style.FramePadding = ImVec2(10, 6);
    style.ItemSpacing = ImVec2(9, 8);
    style.ItemInnerSpacing = ImVec2(7, 6);
    style.ScrollbarSize = 13.0f;
    style.GrabMinSize = 12.0f;
    style.WindowTitleAlign = ImVec2(0.5f, 0.5f);

    // 0 = azul policia, 1 = vermelho, 2 = verde, 3 = ambar
    static const ImVec4 accents[] = {
        { 0.22f, 0.52f, 0.98f, 1.0f }, { 0.90f, 0.24f, 0.28f, 1.0f },
        { 0.16f, 0.70f, 0.47f, 1.0f }, { 0.93f, 0.62f, 0.13f, 1.0f },
    };
    const ImVec4 a = accents[Clamp(g_Settings.theme, 0, 3)];
    auto alpha = [&](float v) { return ImVec4(a.x, a.y, a.z, v); };

    ImVec4* c = style.Colors;
    c[ImGuiCol_Text] = ImVec4(0.92f, 0.94f, 0.97f, 1.0f);
    c[ImGuiCol_TextDisabled] = ImVec4(0.52f, 0.56f, 0.64f, 1.0f);
    c[ImGuiCol_WindowBg] = ImVec4(0.067f, 0.075f, 0.098f, 0.96f);
    c[ImGuiCol_ChildBg] = ImVec4(0.096f, 0.108f, 0.140f, 0.90f);
    c[ImGuiCol_PopupBg] = ImVec4(0.085f, 0.095f, 0.125f, 0.98f);
    c[ImGuiCol_Border] = ImVec4(0.19f, 0.22f, 0.29f, 0.80f);
    c[ImGuiCol_FrameBg] = ImVec4(0.145f, 0.165f, 0.215f, 1.0f);
    c[ImGuiCol_FrameBgHovered] = ImVec4(0.185f, 0.210f, 0.275f, 1.0f);
    c[ImGuiCol_FrameBgActive] = ImVec4(0.215f, 0.245f, 0.320f, 1.0f);
    c[ImGuiCol_TitleBg] = c[ImGuiCol_TitleBgActive] = c[ImGuiCol_TitleBgCollapsed] = ImVec4(0.096f, 0.108f, 0.140f, 1.0f);
    c[ImGuiCol_ScrollbarBg] = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_ScrollbarGrab] = ImVec4(0.22f, 0.25f, 0.33f, 1.0f);
    c[ImGuiCol_CheckMark] = a;
    c[ImGuiCol_SliderGrab] = a;
    c[ImGuiCol_SliderGrabActive] = alpha(0.8f);
    c[ImGuiCol_Button] = ImVec4(0.165f, 0.190f, 0.250f, 1.0f);
    c[ImGuiCol_ButtonHovered] = alpha(0.62f);
    c[ImGuiCol_ButtonActive] = alpha(0.90f);
    c[ImGuiCol_Header] = alpha(0.30f);
    c[ImGuiCol_HeaderHovered] = alpha(0.45f);
    c[ImGuiCol_HeaderActive] = alpha(0.65f);
    c[ImGuiCol_Separator] = c[ImGuiCol_Border];
    c[ImGuiCol_ResizeGrip] = alpha(0.20f);
    c[ImGuiCol_ResizeGripHovered] = alpha(0.60f);
    c[ImGuiCol_ResizeGripActive] = alpha(0.90f);
    c[ImGuiCol_Tab] = ImVec4(0.130f, 0.148f, 0.195f, 1.0f);
    c[ImGuiCol_TabHovered] = alpha(0.70f);
    c[ImGuiCol_TabSelected] = alpha(0.48f);
    c[ImGuiCol_TabSelectedOverline] = a;
    c[ImGuiCol_TextSelectedBg] = alpha(0.40f);
    c[ImGuiCol_NavCursor] = a;

    style.ScaleAllSizes(Scale());
    // ScaleAllSizes trunca a escala do cursor: abaixo de 900p ela virava 0 (cursor invisivel)
    style.MouseCursorScale = std::max(1.0f, Scale());
}

void Menu::Init()
{
    if (initialized) return;
    IDirect3DDevice9* device = (IDirect3DDevice9*)GetD3DDevice();
    if (!device || !RsGlobal.ps || !RsGlobal.ps->window) return;
    gameWindow = RsGlobal.ps->window;

    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.LogFilename = nullptr;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_NoMouseCursorChange;

    LoadFonts();
    ApplyTheme();

    ImGui_ImplWin32_Init(gameWindow);
    ImGui_ImplDX9_Init(device);

    originalWndProc = (WNDPROC)SetWindowLongPtrA(gameWindow, GWLP_WNDPROC, (LONG_PTR)WndProc);
    initialized = true;
}

void Menu::Shutdown()
{
    if (!initialized) return;
    SetCapture(false);
    if (originalWndProc && gameWindow) SetWindowLongPtrA(gameWindow, GWLP_WNDPROC, (LONG_PTR)originalWndProc);
    ImGui_ImplDX9_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    initialized = false;
}

void Menu::OnDeviceLost() { if (initialized) ImGui_ImplDX9_InvalidateDeviceObjects(); }
void Menu::OnDeviceReset() { /* os objetos sao recriados no proximo NewFrame */ }

void Menu::SetCapture(bool value)
{
    if (value == captured) return;
    captured = value;
    PatchMouse(value);
    if (value)
    {
        // descarta o movimento acumulado enquanto o mouse era do jogo
        DIMOUSESTATE2 state;
        ReadDevice(state);
        pointer.haveSystem = false;
        pointer.wheel = 0;
    }
}

void Menu::SetOpen(bool value)
{
    if (open == value) return;
    open = value;
    g_Editor.menuOpen = value;
    if (!value)
    {
        // salva sozinho: ajustes, posicao do menu e as viaturas que foram alteradas
        const int vehicles = Config::AutoSave();
        if (!Config::lastError.empty()) TipMessage::Add(Config::lastError, true);
        else if (vehicles > 0) TipMessage::Add(TR("Salvo automaticamente", "Saved automatically"));
        g_Editor.editing = g_Editor.onlyCurrent = false;
        g_Editor.editColors = g_Editor.showDirection = false;
    }
}

void Menu::SetControllerCursor(bool value) { controllerCursor = value; }

bool Menu::WantsTextInput()
{
    return initialized && (open || controllerCursor) && ImGui::GetIO().WantTextInput;
}



void Menu::Render()
{
    if (!initialized) Init();
    if (!initialized) return;

    const bool paused = FrontEndMenuManager.m_bMenuActive;
    const bool interactive = !paused && (open || controllerCursor);

    // segurar o botao direito fora das janelas devolve o mouse para girar a camera
    static bool looking = false;
    // enquanto gira a camera quem le o mouse e o jogo
    const bool rightDown = (GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0
        || (looking && CPad::NewMouseControllerState.rmb);
    if (!interactive || !rightDown) looking = false;
    else if (!looking && ImGui::GetIO().MouseClicked[1] && !ImGui::GetIO().WantCaptureMouse) looking = true;

    SetCapture(interactive && !looking);

    if (paused) return;
    const bool controller = WindowController::Visible();
    if (!open && !controller && TipMessage::Empty() && !WindowLightgroupMenu::Visible()) return;

    if (reloadFonts)
    {
        reloadFonts = false;
        ImGui_ImplDX9_InvalidateDeviceObjects();
        LoadFonts();
        ApplyTheme();
    }

    ImGuiIO& io = ImGui::GetIO();
    io.MouseDrawCursor = captured;
    // sem captura o mouse pertence ao jogo: o menu nao reage
    if (captured) io.ConfigFlags &= ~ImGuiConfigFlags_NoMouse;
    else io.ConfigFlags |= ImGuiConfigFlags_NoMouse;

    ImGui_ImplDX9_NewFrame();
    ImGui_ImplWin32_NewFrame();
    if (captured) FeedMouse(io);
    ImGui::NewFrame();

    if (open)
    {
        PositionEditor::Draw();
        if (g_Settings.mobileMenu) WindowMobile::Draw();
        else WindowMain::Draw();
    }
    if (controller) WindowController::Draw();
    WindowLightgroupMenu::Draw();
    TipMessage::Draw();

    ImGui::EndFrame();
    ImGui::Render();
    ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());
}
