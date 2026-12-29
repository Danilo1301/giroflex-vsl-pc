#pragma once

#include "pch.h"
#include "LightGroups.h"
#include "Settings.h"
#include "localization/Localization.h"

class Vehicle;

// Segundo menu: mesmas telas, nomes e ordem do menu do mobile (GiroflexVSL V14), usado com o mouse
namespace Mobile {

    struct Style { CRGBA button, secondary, title, background; };
    const Style& CurrentStyle();

    const CRGBA kRed(170, 70, 70, 255), kGreen(70, 150, 100, 255), kBlue(70, 120, 170, 255),
        kAmber(170, 130, 60, 255), kPoint(96, 125, 219, 255);

    float Unit();   // tamanho de 1 "pixel do mobile" na tela do PC

    using Action = std::function<void()>;

    enum class RowType { TEXT, BUTTON, CHECK, VALUE };

    struct Row {
        RowType type = RowType::TEXT;
        std::string label, value;
        CRGBA color = CRGBA(30, 30, 30, 255);
        std::vector<CRGBA> dots;
        bool checked = false;
        float valueWidth = 150.0f;
        bool hold = true;
        Action click;                        // botao / checkbox
        std::function<void(int)> step;       // < >

        Row& Dot(const CRGBA& c) { dots.push_back(c); return *this; }
    };

    // linhas de uma tela; os valores sao passados por copia + funcao que grava
    class Rows {
    public:
        std::vector<Row> list;

        void Text(const std::string& text);
        Row& Button(const std::string& label, Action click);
        Row& Button(const std::string& label, const CRGBA& color, Action click);

        void Check(const std::string& label, bool value, std::function<void(bool)> set);
        void Check(const std::string& label, bool* value, Action changed = {});

        void Int(const std::string& label, int value, int min, int max, int add,
            std::function<void(int)> set, bool hold = true);
        void Int(const std::string& label, int* value, int min, int max, int add,
            Action changed = {}, bool hold = true);

        void Float(const std::string& label, float value, float min, float max, float add,
            std::function<void(float)> set, float mul = 100.0f, int decimals = 0);
        void Float(const std::string& label, float* value, float min, float max, float add,
            Action changed = {}, float mul = 100.0f, int decimals = 0);

        void Options(const std::string& label, int value, const std::vector<std::string>& items,
            std::function<void(int)> set, bool hold = false);
    };

    struct Screen {
        std::string title;
        std::function<void(Rows&)> build;
        LightGroup* group = nullptr;   // a tela so vale enquanto o grupo existir
        bool point = false;            // usa o ponto selecionado (g_Editor.point)
        bool side = false;             // fica no canto (editar posicao / cor), como no mobile
        float width = 320.0f;
        int perPage = 5;
        int page = 0;
        float x = 10.0f, y = 150.0f;   // posicao das telas de canto
    };

    void Push(Screen screen);          // abre por cima (vale a partir do proximo quadro)
    void Pop(int count = 1);
    void Home();                       // volta para a tela inicial

    void Confirm(const std::string& question, Action yes);
    void PositionScreen(const std::string& title, LightGroup* group, std::function<CVector*()> vec, float add,
        bool point, std::function<void(Rows&)> extra = {});
    void ColorScreen(const std::string& title, LightGroup* group, std::function<CRGBA*()> color,
        std::vector<CRGBA>* presets, bool point, Action changed = {});

    float MoveSpeed();                 // "Velocidade mover luzes" x 0.01
    float& MoveSpeedSetting();
    Vehicle* Car();                    // viatura sendo editada

    // telas
    Screen MainScreen();
    Screen GroupsScreen();
    Screen SettingsScreen();
    Screen PanelScreen();
    void OpenWhiteCorona(LightGroup* g);
    void OpenLeds(LightGroup* g);
    void OpenPatterns(LightGroup* g);
    void OpenShadow(LightGroup* g);
    void OpenReflection(LightGroup* g);
    void OpenFlare(LightGroup* g);
    void OpenRotate(LightGroup* g);
    void OpenPointRotate(LightGroup* g);
    void OpenPointShadow(LightGroup* g);
}

#define TRS(pt, en) std::string(TR(pt, en))
