#pragma once

#include "pch.h"

// Texturas PNG de data/textures: trocas das texturas do jogo, coronas extras e sombras
class Textures {
public:
    static void Load();
    static void Unload();
    static void LoadImages();             // carrega os PNGs que ainda faltam (Ctrl + R)

    // data/textures/original/<nome>.png troca a textura de mesmo nome do jogo (coronas e shad_exp).
    // Chamar todo quadro: o jogo recarrega as texturas dele ao comecar outra partida.
    static void SyncOriginals();
    static std::string GameCoronaName(int id);   // nome da textura no eCoronaType ("" se vazio na tabela)
    static std::string CoronaLabel(int id);      // "(id) nome" ou "(id) unused - textura do jogo"

    // data/textures/extraCoronas/<nome>.png: coronas proprias, escolhidas pelo nome
    static RwTexture* Extra(const std::string& name);
    static std::vector<std::string> ExtraNames();

    // data/textures/extraShadows/extra<id>.png: sombras de chao e sombras por ponto
    static RwTexture* Shadow(int id);        // nullptr se nao existir
    static int LastShadow();                 // maior id dos controles do menu (no minimo 11)

private:
    static std::map<std::string, RwTexture*> originals, extras;   // chave em minusculas / nome do arquivo
    static std::map<int, RwTexture*> shadows;
    static std::vector<RwTexture*> owned;
    static RwTexture* LoadPng(const std::string& path);
    static void Replace(RwTexture*& slot, RwTexture*& saved, const std::string& name);
    static void Restore(RwTexture*& slot, RwTexture* saved);
};
