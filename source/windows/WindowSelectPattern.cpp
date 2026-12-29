#include "pch.h"
#include "windows/UICommon.h"
#include "Mod.h"

void WindowSelectPattern::Preview(const Pattern& pattern, const LightGroup* group, float height)
{
    const int n = pattern.Size();
    int total = 0;
    for (const auto& s : pattern.steps) total += s.duration;
    if (n <= 0 || total <= 0) return;

    int t = (int)(GetTickCount() % (unsigned)total);
    const PatternStep* step = &pattern.steps[0];
    for (const auto& s : pattern.steps)
    {
        step = &s;
        if (t < s.duration) break;
        t -= s.duration;
    }

    const float spacing = std::min(height, ImGui::GetFontSize() * 14.0f / n);
    const ImVec2 p = ImGui::GetCursorScreenPos();
    ImDrawList* draw = ImGui::GetWindowDrawList();
    const CRGBA red(255, 40, 40, 255), blue(40, 90, 255, 255);

    for (int i = 0; i < n; i++)
    {
        CRGBA color = i < n / 2.0f ? (group ? group->color1 : red) : (group ? group->color2 : blue);
        if (group && n % 2 == 1 && n > 2 && i == n / 2) color = group->color3;
        if (step->useCustomLedColor && i < (int)step->ledColors.size()) color = step->ledColors[i].corona;
        else if (step->useCustomColor) color = step->customColor;

        const ImVec2 center(p.x + spacing * (i + 0.5f), p.y + height * 0.5f);
        const float r = std::max(2.0f, std::min(spacing, height) * 0.36f);
        if (step->IsOn(i)) draw->AddCircleFilled(center, r, Widgets::ToU32(color));
        else draw->AddCircleFilled(center, r, IM_COL32(52, 58, 74, 255));
    }
    ImGui::Dummy(ImVec2(spacing * n, height));
}

void WindowSelectPattern::Group(Vehicle* vehicle, LightGroup& g)
{
    const int size = g.PatternSize();
    const auto compatible = Patterns::Compatible(size);

    ImGui::Text("%d / %d %s (%d %s)", (int)g.patternCycleSteps.size(), (int)compatible.size(),
        TR("selecionados", "selected"), size, TR("luzes", "lights"));
    if (ImGui::Button(TR("Marcar todos", "Select all"))) g.UseAllPatterns();
    ImGui::SameLine();
    if (ImGui::Button(TR("Desmarcar todos", "Unselect all"))) g.RemovePatternSteps();
    ImGui::SameLine();
    if (ImGui::Button(TR("Proximo", "Next"))) vehicle->NextPattern(&g);

    ImGui::SliderInt(TR("Atraso inicial (patterns)", "Start offset (patterns)"), &g.patternOffset, 0, 30);

    GroupState* state = vehicle->State(&g);

    // ordem de execucao
    if (!g.patternCycleSteps.empty() && ImGui::CollapsingHeader(TR("Ordem e duracao", "Order and duration")))
    {
        int moveFrom = -1, moveTo = -1;
        for (int i = 0; i < (int)g.patternCycleSteps.size(); i++)
        {
            PatternCycleStep& step = g.patternCycleSteps[i];
            ImGui::PushID(i);
            if (ImGui::ArrowButton("up", ImGuiDir_Up) && i > 0) { moveFrom = i; moveTo = i - 1; }
            ImGui::SameLine();
            if (ImGui::ArrowButton("down", ImGuiDir_Down) && i + 1 < (int)g.patternCycleSteps.size())
            { moveFrom = i; moveTo = i + 1; }
            ImGui::SameLine();
            const bool current = state && state->pattern == step.pattern;
            ImGui::TextColored(current ? ImGui::GetStyleColorVec4(ImGuiCol_CheckMark)
                : ImGui::GetStyleColorVec4(ImGuiCol_Text), "%s", step.pattern.c_str());
            ImGui::SameLine(ImGui::GetFontSize() * 15.0f);
            ImGui::SetNextItemWidth(ImGui::GetFontSize() * 9.0f);
            ImGui::DragInt("##duration", &step.duration, 50.0f, 0, 100000,
                step.duration == 0 ? TR("tempo global", "global time") : "%d ms");
            ImGui::PopID();
        }
        if (moveFrom >= 0) std::swap(g.patternCycleSteps[moveFrom], g.patternCycleSteps[moveTo]);
    }

    Widgets::Section(TR("Patterns compativeis", "Compatible patterns"));
    if (compatible.empty())
        ImGui::TextWrapped("%s", TR("Nenhum pattern com esse numero de luzes em data/patterns.",
            "No pattern with this light count in data/patterns."));

    for (Pattern* pattern : compatible)
    {
        ImGui::PushID(pattern);
        bool enabled = g.HasPattern(pattern->name);
        if (ImGui::Checkbox(pattern->name.c_str(), &enabled)) g.SetPattern(pattern->name, enabled);
        ImGui::SameLine(ImGui::GetFontSize() * 13.0f);
        WindowSelectPattern::Preview(*pattern, &g, ImGui::GetFrameHeight());
        if (pattern->HasColors()) { ImGui::SameLine(); ImGui::TextDisabled("%s", TR("multicor", "multicolor")); }
        ImGui::PopID();
    }
}

void WindowSelectPattern::Page()
{
    static int size = 0;   // 0 = todos

    ImGui::Text("%d patterns", (int)Patterns::list.size());
    ImGui::SameLine();
    if (ImGui::Button(TR("Recarregar arquivos", "Reload files"))) Mod::RequestReload();

    ImGui::SliderInt(TR("Filtrar por nº de luzes", "Filter by light count"), &size, 0, 16,
        size == 0 ? TR("todos", "all") : "%d");

    ImGui::BeginChild("##list");
    for (const auto& pattern : Patterns::list)
    {
        if (size != 0 && pattern->Size() != size) continue;
        ImGui::PushID(pattern.get());
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(pattern->name.c_str());
        ImGui::SameLine(ImGui::GetFontSize() * 11.0f);
        WindowSelectPattern::Preview(*pattern, nullptr, ImGui::GetFrameHeight());
        ImGui::SameLine(ImGui::GetFontSize() * 27.0f);
        ImGui::TextDisabled("%d %s%s", (int)pattern->steps.size(), TR("passos", "steps"),
            pattern->HasColors() ? TR(", multicor", ", multicolor") : "");
        ImGui::PopID();
    }
    ImGui::EndChild();
}

