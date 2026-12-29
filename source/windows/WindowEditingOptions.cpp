#include "pch.h"
#include "windows/UICommon.h"

// secao "Visualizacao": opcoes temporarias de edicao (nao sao salvas)
void WindowEditingOptions::Section()
{
    if (Widgets::Fold(TR("Visualizacao", "View")))
    {
        Widgets::Toggle(TR("Acender enquanto edita", "Light up while editing"), &g_Editor.preview);
        Widgets::Toggle(TR("Congelar patterns", "Freeze patterns"), &g_Editor.freeze);
        Widgets::Toggle(TR("Mostrar somente o grupo em edicao", "Show only the edited group"), &g_Editor.onlyCurrent);
        WindowEditingOptions::PointMarkersToggle();
        Widgets::Toggle(TR("Modo edicao (cores/tamanhos de destaque)", "Edit mode (highlight colors/sizes)"),
            &g_Editor.editColors);
        Widgets::Toggle("Debug", &g_Editor.debug);
    }
}

// o mesmo interruptor no painel do grupo, no controlador e nos ajustes
void WindowEditingOptions::AutoPatternToggle()
{
    Widgets::Toggle(TR("Trocar patterns automaticamente (todos)", "Change patterns automatically (all)"),
        &g_Settings.patternAutoSwitch);
}

void WindowEditingOptions::PointMarkersToggle()
{
    Widgets::Toggle(TR("Bolinhas numeradas nos pontos", "Numbered point markers"), &g_Settings.showPoints);
}
