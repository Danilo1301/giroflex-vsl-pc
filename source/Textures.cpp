#include "pch.h"
#include "Textures.h"
#include "Config.h"

namespace {
    constexpr int GAME_CORONAS = 10;               // CORONATYPE_SHINYSTAR..CORONATYPE_TORUS
    RwTexture* gameCoronas[GAME_CORONAS] = {};     // texturas do jogo, para devolver ao sair
    RwTexture* gameShadowExp = nullptr;

    // nome do PNG de cada eCoronaType; vazio = sem nome (o menu mostra so o numero e nada e trocado)
    const char* const CORONA_NAMES[GAME_CORONAS] = {
        "coronastar", "", "coronamoon", "coronareflect", "coronaheadlightline", "", "", "coronaringb", "", "" };

    std::string TextureName(const RwTexture* texture)
    {
        return texture ? std::string(texture->name, strnlen(texture->name, sizeof(texture->name))) : "";
    }
}

std::map<std::string, RwTexture*> Textures::originals, Textures::extras;
std::map<int, RwTexture*> Textures::shadows;
std::vector<RwTexture*> Textures::owned;

// Coronas e sombras sao desenhadas somando a cor na tela e ignoram a transparencia:
// sem multiplicar o RGB pelo alpha, um PNG branco com fundo transparente vira um quadrado.
static void PremultiplyAlpha(RwImage* image)
{
    auto apply = [](RwRGBA& p) {
        p.red = (RwUInt8)(p.red * p.alpha / 255);
        p.green = (RwUInt8)(p.green * p.alpha / 255);
        p.blue = (RwUInt8)(p.blue * p.alpha / 255);
    };
    if (image->depth == 32)
    {
        for (int y = 0; y < image->height; y++)
        {
            RwRGBA* row = reinterpret_cast<RwRGBA*>(image->cpPixels + y * image->stride);
            for (int x = 0; x < image->width; x++) apply(row[x]);
        }
    }
    else if (image->palette && (image->depth == 4 || image->depth == 8))
    {
        for (int i = 0; i < (1 << image->depth); i++) apply(image->palette[i]);
    }
}

RwTexture* Textures::LoadPng(const std::string& path)
{
    RwImage* image = RtPNGImageRead(path.c_str());
    if (!image) return nullptr;

    PremultiplyAlpha(image);

    RwTexture* texture = nullptr;
    RwInt32 width = 0, height = 0, depth = 0, format = 0;
    if (RwImageFindRasterFormat(image, rwRASTERTYPETEXTURE, &width, &height, &depth, &format))
    {
        if (RwRaster* raster = RwRasterCreate(width, height, depth, format))
        {
            RwRasterSetFromImage(raster, image);
            texture = RwTextureCreate(raster);
            if (texture) texture->filterAddressing = (texture->filterAddressing & 0xFFFFFF00) | rwFILTERLINEAR;
            else RwRasterDestroy(raster);
        }
    }
    RwImageDestroy(image);
    return texture;
}

void Textures::Load()
{
    LoadImages();
}

// Nome puro: tambem e a chave do PNG em original/, por isso sem enfeite
std::string Textures::GameCoronaName(int id)
{
    if (id < 0 || id >= GAME_CORONAS) return "";
    return CORONA_NAMES[id];
}

// Texto do menu
std::string Textures::CoronaLabel(int id)
{
    if (id < 0 || id >= GAME_CORONAS) return "";
    const std::string prefix = "(" + std::to_string(id) + ") ";
    if (*CORONA_NAMES[id]) return prefix + CORONA_NAMES[id];
    const std::string game = TextureName(gpCoronaTexture[id]);
    return prefix + (game.empty() ? "unused" : "unused --" + game);
}

void Textures::LoadImages()
{
    const std::filesystem::path dir = Config::DataPath() / "textures";
    std::error_code ec;
    auto load = [&](const std::filesystem::path& file) -> RwTexture* {
        if (!std::filesystem::exists(file, ec)) return nullptr;
        RwTexture* texture = LoadPng(file.string());
        if (texture) owned.push_back(texture);
        else LOG("[Textures] falha ao carregar " << file.string());
        return texture;
    };
    auto folder = [&](const char* name, std::map<std::string, RwTexture*>& out, bool lower) {
        std::error_code e;
        for (std::filesystem::directory_iterator it(dir / name, e), end; !e && it != end; it.increment(e))
        {
            const auto& file = it->path();
            if (Lower(file.extension().string()) != ".png") continue;
            const std::string key = lower ? Lower(file.stem().string()) : file.stem().string();
            if (out.count(key)) continue;
            if (RwTexture* texture = load(file)) out[key] = texture;
        }
    };
    folder("original", originals, true);
    folder("extraCoronas", extras, false);

    for (int id = 1; id <= 50; id++)
        if (!shadows.count(id))
            if (RwTexture* texture = load(dir / "extraShadows" / ("extra" + std::to_string(id) + ".png"))) shadows[id] = texture;
    LOG("[Textures] " << originals.size() << " originais, " << extras.size() << " coronas extras e "
        << shadows.size() << " sombras extras");
}

// A referencia a mais impede que o jogo libere a nossa textura junto com as dele
void Textures::Replace(RwTexture*& slot, RwTexture*& saved, const std::string& name)
{
    if (!slot) return;
    const auto it = originals.find(Lower(name));
    if (it == originals.end() || slot == it->second) return;
    saved = slot;
    slot = it->second;
    slot->refCount++;
}

void Textures::Restore(RwTexture*& slot, RwTexture* saved)
{
    if (!saved || !slot || slot->refCount <= 1) return;
    for (RwTexture* mine : owned)
        if (slot == mine)
        {
            slot->refCount--;
            slot = saved;
            return;
        }
}

void Textures::SyncOriginals()
{
    static bool logged = false;
    if (!logged && gpCoronaTexture[0])
    {
        logged = true;
        for (int i = 0; i < GAME_CORONAS; i++) LOG("[Textures] corona " << i << " = " << TextureName(gpCoronaTexture[i]));
    }
    for (int i = 0; i < GAME_CORONAS; i++) Replace(gpCoronaTexture[i], gameCoronas[i], GameCoronaName(i));

    // shad_exp: o nome vem do arquivo, a textura do jogo e um ponteiro proprio
    const auto it = originals.find("shad_exp");
    if (it != originals.end() && gpShadowExplosionTex && gpShadowExplosionTex != it->second)
    {
        gameShadowExp = gpShadowExplosionTex;
        gpShadowExplosionTex = it->second;
        it->second->refCount++;
    }
}

void Textures::Unload()
{
    for (int i = 0; i < GAME_CORONAS; i++)
    {
        Restore(gpCoronaTexture[i], gameCoronas[i]);
        gameCoronas[i] = nullptr;
    }
    Restore(gpShadowExplosionTex, gameShadowExp);
    gameShadowExp = nullptr;

    for (RwTexture* t : owned) RwTextureDestroy(t);
    owned.clear();
    originals.clear();
    extras.clear();
    shadows.clear();
}

RwTexture* Textures::Extra(const std::string& name)
{
    auto it = extras.find(name);
    return it == extras.end() ? nullptr : it->second;
}

std::vector<std::string> Textures::ExtraNames()
{
    std::vector<std::string> out;
    for (const auto& pair : extras) out.push_back(pair.first);
    return out;
}

RwTexture* Textures::Shadow(int id)
{
    auto it = shadows.find(id);
    return it == shadows.end() ? nullptr : it->second;
}

int Textures::LastShadow()
{
    return std::max(11, shadows.empty() ? 0 : shadows.rbegin()->first);
}
