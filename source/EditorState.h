#pragma once

class LightGroup;

// Opcoes temporarias do editor (nao sao salvas)
struct EditorState {
    bool menuOpen = false;
    bool editing = false;            // aba de grupos/pontos aberta
    bool preview = false;            // acende o giroflex enquanto edita
    bool freeze = false;             // congela os patterns (tudo aceso)
    bool onlyCurrent = false;        // mostra somente o grupo em edicao
    bool editColors = false;         // cores/tamanhos de destaque
    bool showDirection = false;      // direcao do rotator
    bool debug = false;
    LightGroup* group = nullptr;     // grupo selecionado
    int point = 0;
};

extern EditorState g_Editor;
