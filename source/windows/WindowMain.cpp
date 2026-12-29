#include "pch.h"
#include "windows/UICommon.h"
#include "Config.h"

namespace {
    enum Page { PAGE_VEHICLE, PAGE_GROUP, PAGE_POINTS, PAGE_ROTATORS, PAGE_PATTERNS, PAGE_SOUND, PAGE_CONTROLLER, PAGE_SETTINGS, PAGE_HELP };
    int currentPage = PAGE_VEHICLE;

    // garante que o grupo selecionado ainda existe neste modelo
    void ValidateSelection(Vehicle* vehicle)
    {
        LightGroup* selected = nullptr;
        if (vehicle && vehicle->HasLights())
        {
            auto& groups = LightGroups::Get(vehicle->model);
            for (auto& g : groups)
                if (g.get() == g_Editor.group) selected = g.get();
            if (!selected) selected = groups.front().get();
        }
        if (selected != g_Editor.group) g_Editor.point = 0;
        g_Editor.group = selected;
        if (selected && g_Editor.point >= (int)selected->points.size())
            g_Editor.point = std::max(0, (int)selected->points.size() - 1);
    }

    void Header(Vehicle* vehicle, float width)
    {
        const float x = ImGui::GetCursorPosX();
        ImGui::AlignTextToFramePadding();
        ImGui::PushFont(Menu::bold);
        ImGui::TextUnformatted("GIROFLEX VSL");
        ImGui::PopFont();
        ImGui::SameLine();
        if (vehicle) ImGui::TextDisabled("%s %d", TR("modelo", "model"), vehicle->model);
        else ImGui::TextDisabled("%s", TR("Entre em um veiculo", "Get in a vehicle"));

        const float unit = ImGui::GetFontSize();
        const float save = unit * 5.0f, mobile = unit * 7.5f, close = ImGui::GetFrameHeight();
        ImGui::SameLine(x + width - save - mobile - close - ImGui::GetStyle().ItemSpacing.x * 2);
        if (ImGui::Button(TR("Menu mobile", "Mobile menu"), ImVec2(mobile, 0))) g_Settings.mobileMenu = true;
        ImGui::SameLine();
        if (ImGui::Button(TR("Salvar", "Save"), ImVec2(save, 0)))
        {
            if (Config::Save()) TipMessage::Add(TR("Configuracoes salvas", "Settings saved"));
            else TipMessage::Add(Config::lastError, true);
        }
        ImGui::SameLine();
        if (ImGui::Button("X", ImVec2(close, 0))) Menu::SetOpen(false);
        ImGui::Spacing();
    }

    // fileira de abas do mesmo tamanho
    struct Tab { const char* label; Page page; bool enabled; };
    void Tabs(const std::vector<Tab>& tabs, float width, float height, const std::function<bool(Page)>& selected)
    {
        const float each = (width - ImGui::GetStyle().ItemSpacing.x * (tabs.size() - 1)) / tabs.size();
        for (size_t i = 0; i < tabs.size(); i++)
        {
            if (i) ImGui::SameLine();
            const bool on = selected(tabs[i].page);
            ImGui::BeginDisabled(!tabs[i].enabled);
            ImGui::PushStyleColor(ImGuiCol_Button, on ? ImGui::GetStyleColorVec4(ImGuiCol_CheckMark) : ImVec4(0, 0, 0, 0));
            if (ImGui::Button(tabs[i].label, ImVec2(each, height))) currentPage = tabs[i].page;
            ImGui::PopStyleColor();
            ImGui::EndDisabled();
        }
    }

    bool GroupArea(int page) { return page == PAGE_GROUP || page == PAGE_POINTS || page == PAGE_ROTATORS; }
    bool OptionsArea(int page) { return page == PAGE_SETTINGS || page == PAGE_CONTROLLER || page == PAGE_PATTERNS || page == PAGE_HELP; }

    void Navigation(Vehicle* vehicle, bool hasGroup)
    {
        const float width = ImGui::GetContentRegionAvail().x;
        const float height = ImGui::GetFrameHeight() * 1.2f;
        Tabs({ { TR("Viatura", "Vehicle"), PAGE_VEHICLE, true }, { TR("Grupo", "Group"), PAGE_GROUP, hasGroup },
               { TR("Som", "Sound"), PAGE_SOUND, true }, { TR("Opcoes", "Options"), PAGE_SETTINGS, true } },
            width, height, [](Page p) {
                if (p == PAGE_GROUP) return GroupArea(currentPage);
                if (p == PAGE_SETTINGS) return OptionsArea(currentPage);
                return currentPage == p;
            });
        ImGui::Separator();

        auto current = [](Page p) { return currentPage == p; };
        if (GroupArea(currentPage) && hasGroup)
        {
            // trocar de grupo sem voltar para a primeira tela
            auto& groups = LightGroups::Get(vehicle->model);
            ImGui::SetNextItemWidth(width * 0.36f);
            if (ImGui::BeginCombo("##group", g_Editor.group->name.c_str()))
            {
                for (int i = 0; i < (int)groups.size(); i++)
                {
                    ImGui::PushID(i);
                    if (ImGui::Selectable(groups[i]->name.c_str(), groups[i].get() == g_Editor.group))
                    { g_Editor.group = groups[i].get(); g_Editor.point = 0; }
                    ImGui::PopID();
                }
                ImGui::EndCombo();
            }
            ImGui::SameLine();
            Tabs({ { TR("Ajustes", "Settings"), PAGE_GROUP, true }, { TR("Pontos", "Points"), PAGE_POINTS, true },
                   { "Rotator", PAGE_ROTATORS, true } }, ImGui::GetContentRegionAvail().x, 0.0f, current);
        }
        else if (OptionsArea(currentPage))
            Tabs({ { TR("Geral", "General"), PAGE_SETTINGS, true }, { TR("Controlador", "Controller"), PAGE_CONTROLLER, true },
                   { "Patterns", PAGE_PATTERNS, true }, { TR("Ajuda", "Help"), PAGE_HELP, true } }, width, 0.0f, current);
    }
}

void WindowMain::SetPage(int page) { currentPage = page; }

void WindowMain::OpenRotators() { currentPage = PAGE_ROTATORS; }

void WindowMain::Draw()
{
    Vehicle* vehicle = Vehicles::Target();
    ValidateSelection(vehicle);

    const ImVec2 display = ImGui::GetIO().DisplaySize;
    const float scale = Menu::Scale();
    // menu novo: esquece uma vez o tamanho salvo do menu antigo (largo e baixo demais para este)
    if (g_Settings.menuLayout != 2) { g_Settings.menuLayout = 2; g_Settings.menuW = g_Settings.menuH = 0.0f; }
    // onde o jogador deixou o menu; sempre com um pedaco dentro da tela
    ImVec2 size(std::min(600.0f * scale, display.x * 0.95f), std::min(720.0f * scale, display.y * 0.92f));
    ImVec2 position(24.0f, display.y * 0.04f);
    if (g_Settings.menuW > 0.0f && g_Settings.menuH > 0.0f)
    {
        size = ImVec2(std::min(g_Settings.menuW, display.x), std::min(g_Settings.menuH, display.y));
        position.x = std::max(100.0f - size.x, std::min(g_Settings.menuX, display.x - 100.0f));
        position.y = std::max(0.0f, std::min(g_Settings.menuY, display.y - 60.0f));
    }
    ImGui::SetNextWindowSize(size, ImGuiCond_Appearing);
    ImGui::SetNextWindowPos(position, ImGuiCond_Appearing);
    ImGui::SetNextWindowSizeConstraints(ImVec2(540, 340), display);

    if (ImGui::Begin("##giroflex", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse))
    {
        const ImVec2 where = ImGui::GetWindowPos(), current = ImGui::GetWindowSize();
        g_Settings.menuX = where.x; g_Settings.menuY = where.y;
        g_Settings.menuW = current.x; g_Settings.menuH = current.y;

        Header(vehicle, ImGui::GetContentRegionAvail().x);

        const bool hasGroup = vehicle && g_Editor.group;
        if (!hasGroup && GroupArea(currentPage)) currentPage = PAGE_VEHICLE;
        Navigation(vehicle, hasGroup);

        // cada tela guarda a propria rolagem
        ImGui::BeginChild(("##page" + std::to_string(currentPage)).c_str(), ImVec2(0, 0), ImGuiChildFlags_AlwaysUseWindowPadding);
        ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x * 0.52f);

        g_Editor.editing = currentPage == PAGE_GROUP || currentPage == PAGE_POINTS || currentPage == PAGE_ROTATORS;

        switch (currentPage)
        {
        case PAGE_VEHICLE: WindowMain::PageVehicle(vehicle); break;
        case PAGE_GROUP: WindowLightGroup::Page(vehicle); break;
        case PAGE_POINTS: WindowPoint::Page(vehicle); break;
        case PAGE_ROTATORS: WindowRotateObject::Page(vehicle); break;
        case PAGE_PATTERNS: WindowSelectPattern::Page(); break;
        case PAGE_SOUND: WindowSound::Page(vehicle); break;
        case PAGE_CONTROLLER: WindowController::Page(); break;
        case PAGE_SETTINGS: WindowSettings::Page(); break;
        case PAGE_HELP: WindowMain::PageHelp(); break;
        }

        ImGui::PopItemWidth();
        ImGui::EndChild();
    }
    ImGui::End();
}

void WindowMain::PageHelp()
{
    Widgets::Section(TR("Atalhos", "Shortcuts"));
    ImGui::BulletText("%s", TR("Ctrl + L: abrir/fechar este menu", "Ctrl + L: open/close this menu"));
    ImGui::BulletText("%s", TR("Ctrl + K: controlador com o mouse", "Ctrl + K: mouse controller"));
    ImGui::BulletText("%s", TR("Ctrl + J: ligar/desligar o giroflex", "Ctrl + J: toggle lights"));
    ImGui::BulletText("%s", TR("Ctrl + Z (padrao): painel do grupo", "Ctrl + Z (default): group panel"));
    ImGui::BulletText("%s", TR("Ctrl + R: recarregar os arquivos", "Ctrl + R: reload files"));
    ImGui::BulletText("%s", TR("+ / -: proximo / voltar pattern em todas as luzes", "+ / -: next / previous pattern on all lights"));

    Widgets::Section("Mouse");
    ImGui::BulletText("%s", TR("Arraste um marcador para mover o ponto no veiculo (Shift = altura).",
        "Drag a marker to move the point on the vehicle (Shift = height)."));
    ImGui::BulletText("%s", TR("Segure o botao direito fora das janelas para girar a camera.",
        "Hold right click outside windows to rotate the camera."));
    ImGui::BulletText("%s", TR("Ctrl + clique em um controle deslizante para digitar o valor.",
        "Ctrl + click a slider to type the value."));

    Widgets::Section(TR("Arquivos", "Files"));
    ImGui::TextWrapped("data/vehicles, data/patterns, data/audios, data/lights, data/backup");
    ImGui::TextWrapped("%s", TR("Muitos LEDs? O GTA SA original desenha poucas coronas: use um limit adjuster.",
        "Lots of LEDs? Vanilla GTA SA draws few coronas: use a limit adjuster."));
}

void WindowMain::OnConfigReload()
{
    if (WindowLightgroupMenu::Visible()) WindowLightgroupMenu::Toggle(nullptr);
    g_Editor.group = nullptr;
    g_Editor.point = 0;
    WindowMobile::Reset();
}


void WindowMain::PageVehicle(Vehicle* vehicle)
{
    if (!vehicle)
    {
        ImGui::TextWrapped("%s", TR("Entre em um veiculo (ou chegue perto de uma viatura com giroflex) para editar.",
            "Get in a vehicle (or walk up to one with lights) to edit."));
        return;
    }

    const ImVec2 button(ImGui::GetFontSize() * 9.0f, ImGui::GetFrameHeight() * 1.3f);
    if (Widgets::BigButton(TR("Giroflex", "Lights"), vehicle->AnyLightsOn(), IM_COL32(40, 120, 240, 255), button))
        vehicle->SetLights(!vehicle->AnyLightsOn(), true);
    ImGui::SameLine();
    if (Widgets::BigButton(TR("Sirene", "Siren"), vehicle->SirenActive(), IM_COL32(220, 60, 70, 255), button))
        vehicle->SetSiren(!vehicle->SirenActive());
    ImGui::SameLine();
    if (Widgets::BigButton(TR("Sincronizar", "Sync"), false, IM_COL32(240, 170, 40, 255), button))
        vehicle->SyncPatterns();

    Widgets::Section(TR("Grupos de luzes", "Light groups"));
    auto& groups = LightGroups::Get(vehicle->model);

    if (groups.empty())
        ImGui::TextWrapped("%s", TR("Esta viatura ainda nao tem giroflex.", "This vehicle has no lights yet."));

    int duplicate = -1;
    for (int i = 0; i < (int)groups.size(); i++)
    {
        LightGroup& g = *groups[i];
        ImGui::PushID(i);

        ImDrawList* draw = ImGui::GetWindowDrawList();
        const ImVec2 p = ImGui::GetCursorScreenPos();
        const float h = ImGui::GetFrameHeight();
        const CRGBA colors[] = { g.color1, g.color2, g.color3 };
        for (int c = 0; c < 3; c++)
            draw->AddCircleFilled(ImVec2(p.x + h * 0.35f + c * h * 0.55f, p.y + h * 0.5f), h * 0.22f,
                Widgets::ToU32(colors[c]));
        ImGui::Dummy(ImVec2(h * 1.8f, h));
        ImGui::SameLine();

        char label[160];
        std::snprintf(label, sizeof(label), "%s  (%d %s, slot %d)##g", g.name.c_str(), (int)g.points.size(),
            TR("luzes", "lights"), g.lightSlot + 1);
        if (ImGui::Selectable(label, g_Editor.group == &g, ImGuiSelectableFlags_AllowOverlap,
            ImVec2(ImGui::GetContentRegionAvail().x - ImGui::GetFontSize() * 13.0f, h)))
            g_Editor.group = &g;

        ImGui::SameLine();
        if (ImGui::Button(TR("Editar", "Edit"))) { g_Editor.group = &g; g_Editor.point = 0; WindowMain::SetPage(PAGE_GROUP); }
        ImGui::SameLine();
        if (ImGui::Button(TR("Duplicar", "Duplicate"))) duplicate = i;
        ImGui::PopID();
    }

    if (duplicate >= 0)
    {
        g_Editor.group = LightGroups::Duplicate(vehicle->model, duplicate);
        TipMessage::Add(TR("Grupo duplicado", "Group duplicated"));
    }

    ImGui::Spacing();
    if (ImGui::Button(TR("+ Adicionar grupo", "+ Add group"), ImVec2(-1, ImGui::GetFrameHeight() * 1.3f)))
    {
        g_Editor.group = LightGroups::Add(vehicle->model);
        g_Editor.point = 0;
        vehicle->SetLights(true);
        WindowMain::SetPage(PAGE_GROUP);
    }

    if (g_Editor.group)
    {
        Widgets::Section((std::string(TR("Ligar no grupo ", "Turn on in group ")) + g_Editor.group->name).c_str());
        WindowLightGroup::Cards(*g_Editor.group);
        ImGui::Spacing();
    }

    WindowEditingOptions::Section();
}
