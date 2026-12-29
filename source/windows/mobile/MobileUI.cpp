#include "pch.h"
#include "MobileUI.h"
#include "windows/UICommon.h"

#include "EditorState.h"
#include "Vehicles.h"
#include "menu/Menu.h"

// Desenho e navegacao do menu do mobile: caixa de titulo, linhas, setas de pagina e "Fechar" ao lado.
// As medidas sao as do mobile (janela de 320 de largura, linhas de 35), multiplicadas por Unit().
namespace Mobile {

namespace {
    const float TITLE_HEIGHT = 20.0f;
    const float PADDING = 2.0f;

    std::vector<Screen> stack;
    std::vector<std::function<void()>> pending;   // mudancas de tela ficam para depois do desenho
    int stackModel = -1;
    float moveSpeed = 1.0f;
    Vehicle* car = nullptr;

    // botao < > sendo segurado
    ImGuiID heldId = 0;
    double heldSince = 0.0, heldNext = 0.0;

    ImU32 Color(const CRGBA& c, int alpha = 255) { return IM_COL32(c.r, c.g, c.b, alpha); }

    ImFont* Font() { return Menu::mobile ? Menu::mobile : ImGui::GetFont(); }

    // texto dentro de uma caixa; encolhe (ou quebra em duas linhas) quando nao cabe
    void Label(ImDrawList* draw, const std::string& text, ImVec2 a, ImVec2 b, ImU32 color, float align)
    {
        ImFont* font = Font();
        float size = 16.0f * Unit();
        const float width = b.x - a.x;
        ImVec2 extent = font->CalcTextSizeA(size, FLT_MAX, 0.0f, text.c_str());
        float wrap = 0.0f;
        if (extent.x > width)
        {
            const float fit = size * width / extent.x;
            if (fit >= size * 0.78f) size = fit;
            else
            {
                size *= 0.8f;
                wrap = width;
            }
            extent = font->CalcTextSizeA(size, FLT_MAX, wrap, text.c_str());
        }
        const ImVec2 at(a.x + (width - extent.x) * align, a.y + (b.y - a.y - extent.y) * 0.5f);
        draw->AddText(font, size, ImVec2(std::floor(at.x), std::floor(at.y)), color, text.c_str(), nullptr, wrap);
    }

    bool Hit(const char* id, ImVec2 a, ImVec2 b)
    {
        ImGui::SetCursorScreenPos(a);
        return ImGui::InvisibleButton(id, ImVec2(std::max(1.0f, b.x - a.x), std::max(1.0f, b.y - a.y)));
    }

    // caixa clicavel com texto
    bool Box(ImDrawList* draw, const char* id, ImVec2 a, ImVec2 b, const CRGBA& color, const std::string& text,
        ImU32 textColor = IM_COL32_WHITE)
    {
        const bool clicked = Hit(id, a, b);
        CRGBA shown = color;
        if (ImGui::IsItemActive()) shown = CRGBA(50, 50, 50, 255);
        draw->AddRectFilled(a, b, Color(shown));
        if (ImGui::IsItemHovered()) draw->AddRect(a, b, IM_COL32(255, 255, 255, 150), 0.0f, 0, 1.5f);
        Label(draw, text, ImVec2(a.x + 3 * Unit(), a.y), ImVec2(b.x - 3 * Unit(), b.y), textColor, 0.5f);
        return clicked;
    }

    // seta de um valor: um passo no clique e, segurando, continua como no mobile
    void Arrow(ImDrawList* draw, const char* id, ImVec2 a, ImVec2 b, const char* text, int dir, const Row& row)
    {
        Hit(id, a, b);
        const bool active = ImGui::IsItemActive();
        const ImGuiID item = ImGui::GetItemID();
        const double now = ImGui::GetTime();
        if (ImGui::IsItemActivated())
        {
            heldId = item;
            heldSince = now;
            heldNext = now + 0.3;
            row.step(dir);
        }
        else if (active && row.hold && heldId == item && now >= heldNext && ImGui::IsItemHovered())
        {
            heldNext = now + (now - heldSince > 2.0 ? 0.0 : 0.035);
            row.step(dir);
        }
        draw->AddRectFilled(a, b, active ? IM_COL32(50, 50, 50, 255) : ImGui::IsItemHovered()
            ? IM_COL32(225, 230, 245, 255) : IM_COL32_WHITE);
        Label(draw, text, a, b, active ? IM_COL32_WHITE : IM_COL32_BLACK, 0.5f);
    }

    float RowHeight(const Row& row) { return (row.type == RowType::TEXT ? 25.0f : 35.0f) + PADDING * 2; }

    void DrawRow(ImDrawList* draw, const Row& row, ImVec2 pos, float width)
    {
        const float u = Unit();
        const float height = RowHeight(row) * u;
        draw->AddRectFilled(pos, ImVec2(pos.x + width, pos.y + height), Color(CurrentStyle().background));

        const float pad = PADDING * u;
        const ImVec2 a(pos.x + pad, pos.y + pad), b(pos.x + width - pad, pos.y + height - pad);
        const float side = b.y - a.y - pad * 2;

        switch (row.type)
        {
        case RowType::TEXT:
            Label(draw, row.label, a, b, IM_COL32_WHITE, 0.5f);
            break;
        case RowType::BUTTON:
        {
            if (Box(draw, "button", a, b, row.color, row.label) && row.click) row.click();
            // indicadores de cor, da direita para a esquerda
            ImVec2 dot(b.x - side - pad, a.y + pad);
            for (const CRGBA& c : row.dots)
            {
                draw->AddRectFilled(dot, ImVec2(dot.x + side, dot.y + side), Color(c));
                dot.x -= side + pad;
            }
            break;
        }
        case RowType::CHECK:
        {
            const bool clicked = Hit("check", a, b);
            if (ImGui::IsItemHovered()) draw->AddRectFilled(a, b, IM_COL32(255, 255, 255, 22));
            const ImVec2 box(b.x - side - pad, a.y + pad);
            Label(draw, row.label, ImVec2(a.x + 4 * u, a.y), ImVec2(box.x - 4 * u, b.y), IM_COL32_WHITE, 0.0f);
            draw->AddRect(box, ImVec2(box.x + side, box.y + side), IM_COL32(90, 90, 90, 255));
            draw->AddRectFilled(box, ImVec2(box.x + side, box.y + side), IM_COL32_BLACK);
            draw->AddRectFilled(ImVec2(box.x + 2 * u, box.y + 2 * u), ImVec2(box.x + side - 2 * u, box.y + side - 2 * u),
                row.checked ? IM_COL32_WHITE : IM_COL32(51, 51, 51, 255));
            if (clicked && row.click) row.click();
            break;
        }
        case RowType::VALUE:
        {
            const ImVec2 box(b.x - row.valueWidth * u, a.y);
            const float arrow = 50.0f * u;
            Label(draw, row.label, ImVec2(a.x + 4 * u, a.y), ImVec2(box.x - 4 * u, b.y), IM_COL32_WHITE, 0.0f);
            draw->AddRectFilled(box, b, IM_COL32(120, 120, 120, 255));
            Label(draw, row.value, ImVec2(box.x + arrow + 2 * u, a.y), ImVec2(b.x - arrow - 2 * u, b.y),
                IM_COL32_BLACK, 0.5f);
            Arrow(draw, "left", box, ImVec2(box.x + arrow, b.y), "<", -1, row);
            Arrow(draw, "right", ImVec2(b.x - arrow, a.y), b, ">", 1, row);
            break;
        }
        }
    }

    bool Begin(const char* name, ImVec2 pos, ImVec2 size)
    {
        ImGui::SetNextWindowPos(pos);
        ImGui::SetNextWindowSize(size);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, ImVec2(1, 1));
        const bool open = ImGui::Begin(name, nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove
            | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoNav
            | ImGuiWindowFlags_NoScrollWithMouse);
        ImGui::PopStyleVar(3);
        return open;
    }

    void Apply()
    {
        for (auto& change : pending) change();
        pending.clear();
    }

    bool GroupAlive(const LightGroup* group, int model)
    {
        if (!LightGroups::Has(model)) return false;
        for (const auto& g : LightGroups::Get(model))
            if (g.get() == group) return true;
        return false;
    }

    // tira as telas que perderam o grupo / ponto / viatura
    void Validate()
    {
        const int model = car ? car->model : -1;
        if (stack.empty() || model != stackModel)
        {
            stack.clear();
            stack.push_back(MainScreen());
            stackModel = model;
        }
        for (size_t i = 1; i < stack.size(); i++)
        {
            const Screen& s = stack[i];
            if (!s.group) continue;
            if (!GroupAlive(s.group, model) || (s.point && s.group->points.empty()))
            {
                stack.resize(i);
                break;
            }
        }
        const Screen& top = stack.back();
        g_Editor.editing = top.group != nullptr;
        if (top.group)
        {
            if (g_Editor.group != top.group) g_Editor.point = 0;
            g_Editor.group = top.group;
            g_Editor.point = Clamp(g_Editor.point, 0, std::max(0, (int)top.group->points.size() - 1));
        }
    }
}

const Style& CurrentStyle()
{
    static const Style styles[] = {
        { CRGBA(30, 30, 30, 255), CRGBA(100, 100, 100, 255), CRGBA(58, 58, 58, 255), CRGBA(0, 0, 0, 255) },
        { CRGBA(0, 0, 50, 255), CRGBA(96, 125, 219, 255), CRGBA(23, 30, 53, 255), CRGBA(54, 70, 124, 255) },
    };
    return styles[Clamp(g_Settings.mobileStyle, 0, 1)];
}

float Unit()
{
    const float screen = plugin::screen::GetScreenHeight();
    return Clamp(screen / 540.0f, 1.0f, 4.0f) * Clamp(g_Settings.uiScale, 0.6f, 2.0f);
}

float MoveSpeed() { return moveSpeed * 0.01f; }
float& MoveSpeedSetting() { return moveSpeed; }
Vehicle* Car() { return car; }

// ---------------- linhas ----------------

void Rows::Text(const std::string& text)
{
    Row row;
    row.label = text;
    list.push_back(row);
}

Row& Rows::Button(const std::string& label, Action click) { return Button(label, CurrentStyle().button, std::move(click)); }

Row& Rows::Button(const std::string& label, const CRGBA& color, Action click)
{
    Row row;
    row.type = RowType::BUTTON;
    row.label = label;
    row.color = color;
    row.click = std::move(click);
    list.push_back(row);
    return list.back();
}

void Rows::Check(const std::string& label, bool value, std::function<void(bool)> set)
{
    Row row;
    row.type = RowType::CHECK;
    row.label = label;
    row.checked = value;
    row.click = [value, set]() { set(!value); };
    list.push_back(row);
}

void Rows::Check(const std::string& label, bool* value, Action changed)
{
    Check(label, *value, [value, changed](bool v) { *value = v; if (changed) changed(); });
}

void Rows::Int(const std::string& label, int value, int min, int max, int add, std::function<void(int)> set, bool hold)
{
    Row row;
    row.type = RowType::VALUE;
    row.label = label;
    row.value = std::to_string(value);
    row.hold = hold;
    row.step = [value, min, max, add, set](int dir) {
        // um valor ja fora da faixa nao pula para dentro dela
        int next = value + dir * add;
        if (dir > 0) next = std::min(next, std::max(value, max));
        else next = std::max(next, std::min(value, min));
        if (next != value) set(next);
    };
    list.push_back(row);
}

void Rows::Int(const std::string& label, int* value, int min, int max, int add, Action changed, bool hold)
{
    Int(label, *value, min, max, add, [value, changed](int v) { *value = v; if (changed) changed(); }, hold);
}

void Rows::Float(const std::string& label, float value, float min, float max, float add, std::function<void(float)> set,
    float mul, int decimals)
{
    Row row;
    row.type = RowType::VALUE;
    row.label = label;
    double shown = (double)value * mul;
    if (decimals == 0) shown = std::floor(shown + 0.5);
    if (std::fabs(shown) < 0.0005) shown = 0.0;
    char text[32];
    std::snprintf(text, sizeof(text), "%.*f", decimals, shown);
    row.value = text;
    row.step = [value, min, max, add, set](int dir) {
        float next = value + dir * add;
        if (dir > 0) next = std::min(next, std::max(value, max));
        else next = std::max(next, std::min(value, min));
        if (std::fabs(next) < 0.00001f) next = 0.0f;
        if (next != value) set(next);
    };
    list.push_back(row);
}

void Rows::Float(const std::string& label, float* value, float min, float max, float add, Action changed, float mul,
    int decimals)
{
    Float(label, *value, min, max, add, [value, changed](float v) { *value = v; if (changed) changed(); }, mul, decimals);
}

void Rows::Options(const std::string& label, int value, const std::vector<std::string>& items,
    std::function<void(int)> set, bool hold)
{
    Row row;
    row.type = RowType::VALUE;
    row.label = label;
    row.valueWidth = 178.0f;
    row.hold = hold;
    const int count = (int)items.size();
    value = Clamp(value, 0, std::max(0, count - 1));
    row.value = count ? items[value] : "-";
    row.step = [value, count, set](int dir) {
        const int next = Clamp(value + dir, 0, std::max(0, count - 1));
        if (next != value) set(next);
    };
    list.push_back(row);
}

// ---------------- navegacao ----------------

void Push(Screen screen)
{
    pending.push_back([screen]() mutable {
        screen.page = 0;
        stack.push_back(screen);
    });
}

void Pop(int count)
{
    pending.push_back([count]() {
        for (int i = 0; i < count && stack.size() > 1; i++) stack.pop_back();
    });
}

void Home()
{
    pending.push_back([]() { if (stack.size() > 1) stack.resize(1); });
}

void Confirm(const std::string& question, Action yes)
{
    Screen s;
    s.title = "Info";
    s.width = 260.0f;
    s.build = [question, yes](Rows& r) {
        r.Text(question);
        r.Button(TRS("Sim", "Yes"), [yes]() { Pop(); yes(); });
        r.Button(TRS("Nao", "No"), kRed, []() { Pop(); });
    };
    Push(s);
}

void PositionScreen(const std::string& title, LightGroup* group, std::function<CVector*()> vec, float add, bool point,
    std::function<void(Rows&)> extra)
{
    Screen s;
    s.title = title;
    s.group = group;
    s.point = point;
    s.side = true;
    s.width = 240.0f;
    s.build = [vec, add, extra](Rows& r) {
        CVector* v = vec();
        if (!v) return;
        r.Float("X", &v->x, -1000.0f, 1000.0f, add);
        r.Float("Y", &v->y, -1000.0f, 1000.0f, add);
        r.Float("Z", &v->z, -1000.0f, 1000.0f, add);
        if (extra) extra(r);
    };
    Push(s);
}

void ColorScreen(const std::string& title, LightGroup* group, std::function<CRGBA*()> color,
    std::vector<CRGBA>* presets, bool point, Action changed)
{
    Screen s;
    s.title = title;
    s.group = group;
    s.point = point;
    s.side = true;
    s.width = 240.0f;
    s.build = [=](Rows& r) {
        CRGBA* c = color();
        if (!c) return;
        const char* names[] = { "R", "G", "B", "A" };
        unsigned char* channels[] = { &c->r, &c->g, &c->b, &c->a };
        for (int i = 0; i < 4; i++)
        {
            unsigned char* channel = channels[i];
            r.Int(names[i], *channel, 0, 255, 1, [channel, changed](int v) {
                *channel = (unsigned char)v;
                if (changed) changed();
            });
        }
        r.Button(TRS("Editar cor", "Edit color"), [=]() {
            Screen list = {};
            list.title = TRS("Editar cor", "Edit color");
            list.group = group;
            list.point = point;
            list.side = true;
            list.width = 240.0f;
            list.build = [color, presets, changed](Rows& rows) {
                CRGBA* target = color();
                if (!target) return;
                for (int i = 0; i < (int)presets->size(); i++)
                {
                    const CRGBA preset = (*presets)[i];
                    rows.Button(std::to_string(i), preset, [target, preset, changed]() {
                        *target = preset;
                        if (changed) changed();
                        Pop();
                    });
                }
            };
            Push(list);
        });
    };
    Push(s);
}

}

// ---------------- desenho ----------------

void WindowMobile::Reset()
{
    Mobile::stack.clear();
    Mobile::pending.clear();
}

void WindowMobile::Draw()
{
    using namespace Mobile;
    car = Vehicles::Target();
    Validate();

    Screen& screen = stack.back();
    Rows rows;
    screen.build(rows);

    const float u = Unit();
    const ImVec2 display = ImGui::GetIO().DisplaySize;
    const int pages = std::max(1, ((int)rows.list.size() + screen.perPage - 1) / screen.perPage);
    screen.page = Clamp(screen.page, 0, pages - 1);
    const int first = screen.page * screen.perPage;
    const int last = std::min((int)rows.list.size(), first + screen.perPage);

    const float width = std::floor(screen.width * u);
    float height = TITLE_HEIGHT * u;
    for (int i = first; i < last; i++) height += RowHeight(rows.list[i]) * u;

    // posicao: onde o jogador deixou (telas de canto tem a propria)
    float x = screen.side ? screen.x : g_Settings.mobileX;
    float y = screen.side ? screen.y : g_Settings.mobileY;
    if (!screen.side && x < 0.0f) { x = 80.0f; y = 150.0f; }
    const ImVec2 pos(std::floor(Clamp(x * u, 0.0f, std::max(0.0f, display.x - width))),
        std::floor(Clamp(y * u, 0.0f, std::max(0.0f, display.y - height))));

    const bool back = stack.size() > 1;
    int turn = 0;
    bool close = false;

    if (Begin("##mobile", pos, ImVec2(width, height)))
    {
        ImDrawList* draw = ImGui::GetWindowDrawList();

        // barra de titulo (arraste para mover)
        const ImVec2 titleEnd(pos.x + width, pos.y + TITLE_HEIGHT * u);
        Hit("title", pos, titleEnd);
        if (ImGui::IsItemActive())
        {
            const ImVec2 delta = ImGui::GetIO().MouseDelta;
            if (delta.x != 0.0f || delta.y != 0.0f)
            {
                const float nx = (pos.x + delta.x) / u, ny = (pos.y + delta.y) / u;
                if (screen.side) { screen.x = nx; screen.y = ny; }
                else { g_Settings.mobileX = std::max(0.0f, nx); g_Settings.mobileY = std::max(0.0f, ny); }
            }
        }
        draw->AddRectFilled(pos, titleEnd, Color(CurrentStyle().title));
        Label(draw, screen.title, ImVec2(pos.x + 4 * u, pos.y), titleEnd, IM_COL32_WHITE, 0.0f);

        ImVec2 at(pos.x, titleEnd.y);
        ImGui::PushID((int)stack.size());
        for (int i = first; i < last; i++)
        {
            ImGui::PushID(i);
            DrawRow(draw, rows.list[i], at, width);
            ImGui::PopID();
            at.y += RowHeight(rows.list[i]) * u;
        }
        ImGui::PopID();

        if (ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem))
        {
            const float wheel = ImGui::GetIO().MouseWheel;
            if (wheel != 0.0f) turn = wheel > 0.0f ? -1 : 1;
            if (ImGui::IsMouseClicked(ImGuiMouseButton_Right)) close = back;
        }
    }
    ImGui::End();

    // setas de pagina e "Fechar", fora da janela como no mobile (vao para o outro lado se nao couber)
    const bool fitsRight = pos.x + width + 100.0f * u <= display.x;
    const bool fitsLeft = pos.x >= 60.0f * u;
    if (screen.page > 0)
    {
        const ImVec2 at(fitsLeft ? pos.x - 60.0f * u : pos.x + width + 20.0f * u, pos.y + (fitsLeft ? 20.0f : 150.0f) * u);
        const ImVec2 size(40.0f * u, 40.0f * u);
        if (Begin("##mobileprev", at, size)
            && Box(ImGui::GetWindowDrawList(), "prev", at, ImVec2(at.x + size.x, at.y + size.y), CurrentStyle().background, "<"))
            turn = -1;
        ImGui::End();
    }
    const float right = fitsRight ? pos.x + width + 20.0f * u : std::max(0.0f, pos.x - 100.0f * u);
    if (screen.page < pages - 1)
    {
        const ImVec2 at(right, pos.y + 20.0f * u), size(40.0f * u, 40.0f * u);
        if (Begin("##mobilenext", at, size)
            && Box(ImGui::GetWindowDrawList(), "next", at, ImVec2(at.x + size.x, at.y + size.y), CurrentStyle().background, ">"))
            turn = 1;
        ImGui::End();
    }
    if (back)
    {
        const ImVec2 at(right, pos.y + 80.0f * u), size(80.0f * u, 40.0f * u);
        if (Begin("##mobileback", at, size)
            && Box(ImGui::GetWindowDrawList(), "back", at, ImVec2(at.x + size.x, at.y + size.y), CurrentStyle().background,
                TRS("Fechar", "Close")))
            close = true;
        ImGui::End();
    }

    screen.page = Clamp(screen.page + turn, 0, pages - 1);
    if (close) Pop();
    Apply();
}

