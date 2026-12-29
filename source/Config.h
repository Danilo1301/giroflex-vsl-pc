#pragma once

#include "LightGroups.h"
#include "Settings.h"

class Config {
public:
    static std::string lastError;

    static std::filesystem::path DataPath();
    static void Load();               // settings, textos, patterns e viaturas
    static bool Save();               // nunca apaga: guarda copia em data/backup
    static int AutoSave();            // ajustes + so as viaturas alteradas; retorna quantas
    static void SaveSettings();
    static void SaveVehicle(int modelId);

    // viatura removida no menu
    static void ForgetGroupFile(int modelId, const std::string& file);

private:
    struct Source {
        std::filesystem::path singleFile;   // data/vehicles/490.json (formato padrao)
        std::filesystem::path folder;       // <id>/lightgroups/*.json (modloader e formato antigo)
        std::set<std::string> files;        // arquivos de grupo carregados
        bool broken = false;                // <id>.json com erro: nunca sobrescrever
    };
    static std::map<int, Source> sources;
    static std::map<int, std::string> saved;     // como cada viatura esta no disco
    static std::string Snapshot(int modelId);

    static void LoadSettings();
    static void LoadPatterns();
    static void LoadPatternFolder(const std::filesystem::path& folder);
    static void LoadVehicles();
    static void LoadVehicleFolder(int modelId, const std::filesystem::path& folder);
    static void LoadVehicleFile(int modelId, const std::filesystem::path& file);
    static bool ReadJson(const std::filesystem::path& file, Json::Value& out);
    static bool WriteJson(const std::filesystem::path& file, const Json::Value& value);
    static bool WriteText(const std::filesystem::path& path, const std::string& text);
    static void Backup(const std::filesystem::path& file);
    static std::vector<std::filesystem::path> FindModloaderFolders(const std::string& marker);
};
