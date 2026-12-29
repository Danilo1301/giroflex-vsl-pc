#include "pch.h"
#include "Config.h"
#include "localization/Localization.h"

namespace fs = std::filesystem;

Settings g_Settings;
std::string Config::lastError;
std::map<int, Config::Source> Config::sources;
std::map<int, std::string> Config::saved;

static std::set<std::string> s_BackedUp;

fs::path Config::DataPath()
{
    return fs::path(PLUGIN_PATH("data"));
}

static int ParseModelId(const std::string& text)
{
    char* end = nullptr;
    const long id = std::strtol(text.c_str(), &end, 10);
    if (end == text.c_str() || *end != '\0' || id < 0 || id > 100000) return -1;
    return (int)id;
}

static std::vector<fs::path> ListDir(const fs::path& dir)
{
    std::vector<fs::path> out;
    std::error_code ec;
    for (fs::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec))
        out.push_back(it->path());
    std::sort(out.begin(), out.end());
    return out;
}

// O ModelExtras varre a modloader inteira e le todo .json com nome de viatura (596.json) como
// sirene dele; com o nosso formato o jogo fecha. Um arquivo ".ignore" faz ele pular a pasta.
static void HideFromModelExtras(const fs::path& folder)
{
    std::error_code ec;
    const fs::path mark = folder / ".ignore";
    if (!fs::is_directory(folder, ec) || fs::exists(mark, ec)) return;

    // pasta que tambem tem configuracao feita para o ModelExtras continua visivel para ele
    fs::recursive_directory_iterator it(folder, fs::directory_options::skip_permission_denied, ec), end;
    for (; !ec && it != end; it.increment(ec))
    {
        const std::string extension = Lower(it->path().extension().string());
        if (extension == ".jsonc" || extension == ".eml" || extension == ".ivfc")
        {
            LOG("[Config] " << folder.filename().string() << " tem arquivo do ModelExtras: nao foi ocultada dele");
            return;
        }
    }
    std::ofstream(mark, std::ios::app);
}

static std::string SafeFileName(const std::string& name)
{
    std::string out;
    for (char c : name)
        out += (std::isalnum((unsigned char)c) || c == ' ' || c == '-' || c == '_' || c == '(' || c == ')') ? c : '_';
    while (!out.empty() && (out.back() == ' ' || out.back() == '.')) out.pop_back();
    return out.empty() ? "lightgroup" : out;
}

bool Config::ReadJson(const fs::path& path, Json::Value& out)
{
    std::ifstream file(path, std::ios::binary);
    if (!file) return false;

    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string text = buffer.str();
    if (text.size() >= 3 && text.compare(0, 3, "\xEF\xBB\xBF") == 0) text.erase(0, 3);

    Json::Reader reader;
    if (!reader.parse(text, out, false))
    {
        lastError = "JSON invalido: " + path.filename().string();
        LOG("[Config] " << lastError << " - " << reader.getFormattedErrorMessages());
        return false;
    }
    return true;
}

void Config::Backup(const fs::path& file)
{
    std::error_code ec;
    if (!fs::exists(file, ec) || !s_BackedUp.insert(file.string()).second) return;

    // data/backup/<pasta>/<arquivo>
    const fs::path target = DataPath() / "backup" / file.parent_path().parent_path().filename()
        / file.parent_path().filename() / file.filename();
    fs::create_directories(target.parent_path(), ec);
    fs::copy_file(file, target, fs::copy_options::overwrite_existing, ec);
}

// Escreve em um temporario e troca, para nao corromper o arquivo se o jogo fechar
bool Config::WriteJson(const fs::path& path, const Json::Value& value)
{
    Json::StyledWriter writer;
    return WriteText(path, writer.write(value));
}

bool Config::WriteText(const fs::path& path, const std::string& text)
{
    std::error_code ec;
    fs::create_directories(path.parent_path(), ec);
    Backup(path);

    fs::path tmp = path;
    tmp += ".tmp";
    {
        std::ofstream file(tmp, std::ios::binary | std::ios::trunc);
        file << text;
        if (!file.good())
        {
            lastError = "Erro ao salvar " + path.filename().string();
            LOG("[Config] " << lastError);
            return false;
        }
    }
    fs::copy_file(tmp, path, fs::copy_options::overwrite_existing, ec);
    const bool ok = !ec;
    fs::remove(tmp, ec);
    if (!ok) lastError = "Erro ao salvar " + path.filename().string();
    return ok;
}

std::vector<fs::path> Config::FindModloaderFolders(const std::string& marker)
{
    std::vector<fs::path> out;
    const fs::path root(GAME_PATH("modloader"));
    std::error_code ec;
    if (!fs::is_directory(root, ec)) return out;

    // pastas do proprio mod que ja sao carregadas a parte: data/patterns, data/backup,
    // data/vehicles e data/vehicles/<id>. Pacotes com outro nome dentro de data/vehicles sao lidos aqui.
    std::vector<std::string> skip;
    for (const char* name : { "patterns", "backup" })
        skip.push_back(Lower(fs::weakly_canonical(DataPath() / name, ec).string()));
    const std::string vehicles = Lower(fs::weakly_canonical(DataPath() / "vehicles", ec).string());
    fs::recursive_directory_iterator it(root, fs::directory_options::skip_permission_denied, ec), end;
    for (; !ec && it != end; it.increment(ec))
    {
        if (it.depth() > 6) { it.disable_recursion_pending(); continue; }
        std::error_code ec2;
        if (!it->is_regular_file(ec2) || it->path().filename().string() != marker) continue;

        const fs::path folder = it->path().parent_path();
        const std::string canon = Lower(fs::weakly_canonical(folder, ec2).string());
        bool ownFolder = false;
        for (const auto& s : skip)
            if (canon == s || canon.rfind(s + "\\", 0) == 0) ownFolder = true;
        if (canon == vehicles) ownFolder = true;
        else if (canon.rfind(vehicles + "\\", 0) == 0)
        {
            const std::string first = canon.substr(vehicles.size() + 1);
            if (ParseModelId(first.substr(0, first.find('\\'))) >= 0) ownFolder = true;
        }
        if (ownFolder) continue;
        out.push_back(folder);
    }
    std::sort(out.begin(), out.end());
    return out;
}

void Config::Load()
{
    lastError.clear();
    std::error_code ec;
    fs::create_directories(DataPath() / "patterns", ec);
    fs::create_directories(DataPath() / "vehicles", ec);
    HideFromModelExtras(DataPath());
    fs::create_directories(DataPath() / "localization", ec);

    LoadSettings();
    Localization::current = g_Settings.language;
    Localization::Load((DataPath() / "localization").string());
    LoadPatterns();
    LoadVehicles();
}

// data/settings.ini: todas as opcoes. side_lights_visible_range tem o mesmo nome do settings.ini do mobile.
static std::map<std::string, std::string> ReadIniValues(const fs::path& path)
{
    std::map<std::string, std::string> values;
    std::ifstream file(path, std::ios::binary);
    std::string line;
    bool first = true;
    while (std::getline(file, line))
    {
        if (first && line.compare(0, 3, "\xEF\xBB\xBF") == 0) line.erase(0, 3);
        first = false;
        line = Trim(line);
        if (line.empty() || line[0] == ';' || line[0] == '#' || line[0] == '[') continue;
        const size_t equal = line.find('=');
        if (equal == std::string::npos) continue;
        values[Lower(Trim(line.substr(0, equal)))] = Trim(line.substr(equal + 1));
    }
    return values;
}

static std::string SettingsToIni()
{
    std::string text = "[General]\r\n"
        "; Range in degrees for the lights (when direction is set to SIDES) is visible. Default is 80.0\r\n";
    IniWriter w{ text };
    w("side_lights_visible_range", g_Settings.sideRange);
    g_Settings.Fields(w);
    return text;
}

void Config::LoadSettings()
{
    g_Settings = Settings();
    Keybinds::Reset();

    // settings.json de versoes antigas: importado uma vez para o settings.ini
    const fs::path json = DataPath() / "settings.json";
    const fs::path ini = DataPath() / "settings.ini";
    std::error_code ec;
    Json::Value value;
    const bool oldJson = fs::exists(json, ec) && ReadJson(json, value) && value.isObject();
    const bool hasIni = fs::exists(ini, ec);
    const auto values = ReadIniValues(ini);
    IniReader r{ values };
    g_Settings.Fields(r);
    r("side_lights_visible_range", g_Settings.sideRange);

    // enquanto o settings.json existir ele ainda e o mais novo: vale por cima do ini
    if (oldJson)
    {
        JsonReader j{ value };
        g_Settings.Fields(j);
    }

    g_Settings.sideRange = Clamp(g_Settings.sideRange, 0.0f, 180.0f);
    g_Settings.timeBetweenPatterns = Clamp(g_Settings.timeBetweenPatterns, 100, 100000);
    g_Settings.pullTimes = Clamp(g_Settings.pullTimes, 1, 3);
    g_Settings.pullOnMs = Clamp(g_Settings.pullOnMs, 100, 1000);
    g_Settings.pullOffMs = Clamp(g_Settings.pullOffMs, 50, 1000);
    g_Settings.uiScale = Clamp(g_Settings.uiScale, 0.6f, 2.5f);
    g_Settings.controllerScale = Clamp(g_Settings.controllerScale, 0.3f, 2.5f);
    g_Settings.sirenMaxDistance = Clamp(g_Settings.sirenMaxDistance, 100, 800);
    g_Settings.lightIdOffset = Clamp(g_Settings.lightIdOffset, 0, 100000);

    if (oldJson && WriteText(ini, SettingsToIni()))
    {
        fs::path done = json;
        done += ".importado";
        fs::rename(json, done, ec);
        LOG("[Config] settings.json importado para settings.ini");
    }
    else if (!oldJson && !hasIni) WriteText(ini, SettingsToIni());   // primeira vez
}

void Config::SaveSettings()
{
    g_Settings.language = Localization::current;

    WriteText(DataPath() / "settings.ini", SettingsToIni());
}

void Config::LoadPatternFolder(const fs::path& folder)
{
    for (const auto& file : ListDir(folder))
    {
        if (Lower(file.extension().string()) != ".json") continue;

        std::string name = file.filename().string();
        name = name.substr(0, name.rfind('.'));

        try
        {
            Json::Value value;
            if (ReadJson(file, value)) Patterns::Add(name, value);
        }
        catch (const std::exception& e)
        {
            LOG("[Config] Erro no pattern " << name << ": " << e.what());
        }
    }
}

void Config::LoadPatterns()
{
    Patterns::Clear();
    // o primeiro com o mesmo nome vence: pacotes da modloader tem prioridade
    for (const auto& folder : FindModloaderFolders(".vsl-patterns-config"))
        LoadPatternFolder(folder);
    LoadPatternFolder(DataPath() / "patterns");
    Patterns::Sort();
    LOG("[Config] " << Patterns::list.size() << " patterns");
}

void Config::LoadVehicleFile(int modelId, const fs::path& path)
{
    try
    {
        Json::Value value;
        if (!ReadJson(path, value) || !value.isObject() || !value["lightGroups"].isArray())
        {
            lastError = "JSON invalido: " + path.filename().string();
            LOG("[Config] " << lastError);
            sources[modelId].broken = true;
            return;
        }

        auto& list = LightGroups::Get(modelId);
        for (const auto& j : value["lightGroups"])
        {
            auto group = std::make_unique<LightGroup>();
            group->FromJSON(j);
            if (group->name == "Light group") group->name = "Luzes " + std::to_string(list.size() + 1);
            list.push_back(std::move(group));
        }
        sources[modelId].singleFile = path;
    }
    catch (const std::exception& e)
    {
        lastError = "Erro em " + path.filename().string();
        LOG("[Config] " << lastError << ": " << e.what());
        sources[modelId].broken = true;
    }
}

void Config::LoadVehicleFolder(int modelId, const fs::path& folder)
{
    Source& source = sources[modelId];
    source.folder = folder;

    for (const auto& file : ListDir(folder / "lightgroups"))
    {
        if (Lower(file.extension().string()) != ".json") continue;
        try
        {
            Json::Value value;
            if (!ReadJson(file, value) || !value.isObject()) continue;

            auto group = std::make_unique<LightGroup>();
            group->sourceFile = file.filename().string();
            group->FromJSON(value);
            source.files.insert(group->sourceFile);
            LightGroups::Get(modelId).push_back(std::move(group));
        }
        catch (const std::exception& e)
        {
            lastError = "Erro em " + file.filename().string();
            LOG("[Config] " << lastError << ": " << e.what());
        }
    }
}

// Prioridade: modloader > data/vehicles/<id>.json > data/vehicles/<id>/ (formato antigo)
void Config::LoadVehicles()
{
    LightGroups::Clear();
    sources.clear();

    for (const auto& folder : FindModloaderFolders(".vsl-vehicle-config"))
    {
        HideFromModelExtras(folder);
        // <id>.json dentro do pacote (o nome da pasta e livre)
        for (const auto& file : ListDir(folder))
        {
            if (Lower(file.extension().string()) != ".json") continue;
            const int model = ParseModelId(file.stem().string());
            if (model >= 0 && !sources.count(model)) LoadVehicleFile(model, file);
        }
        // ou a pasta com o ID no nome e os grupos em lightgroups/
        const int id = ParseModelId(folder.filename().string());
        if (id >= 0 && !sources.count(id)) LoadVehicleFolder(id, folder);
    }

    std::error_code ec;
    const auto entries = ListDir(DataPath() / "vehicles");
    for (const auto& entry : entries)
    {
        if (fs::is_directory(entry, ec) || Lower(entry.extension().string()) != ".json") continue;
        const int id = ParseModelId(entry.stem().string());
        if (id >= 0 && !sources.count(id)) LoadVehicleFile(id, entry);
    }
    // um <id>.json vazio (grupos excluidos no menu) tambem esconde a pasta antiga
    for (const auto& entry : entries)
    {
        if (!fs::is_directory(entry, ec)) continue;
        const int id = ParseModelId(entry.filename().string());
        if (id >= 0 && !sources.count(id)) LoadVehicleFolder(id, entry);
    }
    saved.clear();
    for (const auto& pair : LightGroups::byModel) saved[pair.first] = Snapshot(pair.first);
    LOG("[Config] " << LightGroups::byModel.size() << " viaturas");
}

std::string Config::Snapshot(int modelId)
{
    std::string out;
    for (auto& group : LightGroups::Get(modelId))
    {
        Json::FastWriter writer;
        out += writer.write(group->ToJSON());
    }
    return out;
}

int Config::AutoSave()
{
    lastError.clear();
    SaveSettings();

    std::set<int> models;
    for (const auto& pair : LightGroups::byModel) models.insert(pair.first);
    for (const auto& pair : sources) models.insert(pair.first);

    int count = 0;
    for (int id : models)
    {
        // arquivo que nao mudou fica como esta (inclusive se foi editado por fora)
        const std::string now = Snapshot(id);
        if (now == saved[id]) continue;
        const std::string before = lastError;
        SaveVehicle(id);
        if (lastError != before) continue;
        saved[id] = now;
        count++;
    }
    return count;
}

void Config::ForgetGroupFile(int modelId, const std::string& file)
{
    auto it = sources.find(modelId);
    if (it == sources.end() || file.empty() || !it->second.files.count(file)) return;

    const fs::path path = it->second.folder / "lightgroups" / file;
    std::error_code ec;
    Backup(path);
    fs::remove(path, ec);          // a copia fica em data/backup
    it->second.files.erase(file);
}

void Config::SaveVehicle(int modelId)
{
    auto& list = LightGroups::Get(modelId);
    Source& source = sources[modelId];

    if (source.broken)
    {
        if (!list.empty()) lastError = "Corrija o " + std::to_string(modelId) + ".json antes de salvar";
        return;
    }

    // pasta antiga dentro de data/ vira <id>.json (a pasta fica como estava)
    const bool oldFolder = !source.folder.empty() && source.folder.parent_path() == DataPath() / "vehicles";
    const bool newVehicle = source.folder.empty() && source.singleFile.empty();
    if (newVehicle && list.empty()) return;
    if (oldFolder || newVehicle)
    {
        source.singleFile = DataPath() / "vehicles" / (std::to_string(modelId) + ".json");
        source.folder.clear();
        source.files.clear();
    }

    if (!source.singleFile.empty())
    {
        Json::Value root(Json::objectValue), groups(Json::arrayValue);
        for (auto& g : list)
        {
            Json::Value j = g->ToJSON();
            Json::Value patterns(Json::objectValue);
            for (const auto& s : g->patternCycleSteps) patterns[s.pattern] = true;
            j["patterns"] = patterns;
            groups.append(j);
        }
        root["lightGroups"] = groups;
        root["version"] = 3;
        WriteJson(source.singleFile, root);
        return;
    }

    // viatura de um pacote na modloader: salva na propria pasta, no formato dele
    std::error_code ec;
    fs::create_directories(source.folder / "lightgroups", ec);
    std::ofstream(source.folder / ".vsl-vehicle-config", std::ios::app);
    HideFromModelExtras(source.folder);

    std::set<std::string> used;
    for (auto& g : list)
    {
        std::string file = g->sourceFile;
        if (file.empty() || used.count(Lower(file)))
        {
            const std::string base = SafeFileName(g->name);
            file = base + ".json";
            for (int n = 2; used.count(Lower(file)) || fs::exists(source.folder / "lightgroups" / file, ec); n++)
                file = base + " " + std::to_string(n) + ".json";
        }
        g->sourceFile = file;
        used.insert(Lower(file));
        source.files.insert(file);
        WriteJson(source.folder / "lightgroups" / file, g->ToJSON());
    }

    // grupos excluidos no menu (copia fica em data/backup)
    const auto previous = source.files;
    for (const auto& file : previous)
        if (!used.count(Lower(file))) ForgetGroupFile(modelId, file);
}

bool Config::Save()
{
    lastError.clear();
    SaveSettings();

    std::set<int> models;
    for (const auto& pair : LightGroups::byModel) models.insert(pair.first);
    for (const auto& pair : sources) models.insert(pair.first);
    for (int id : models)
    {
        const std::string before = lastError;
        SaveVehicle(id);
        if (lastError == before) saved[id] = Snapshot(id);
    }

    return lastError.empty();
}
