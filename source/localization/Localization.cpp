#include "pch.h"
#include "Localization.h"

std::string Localization::current = "pt-br";
std::vector<std::string> Localization::available = { "pt-br", "en" };
std::map<std::string, std::map<std::string, std::string>> Localization::extra;

void Localization::Load(const std::string& dir)
{
    available = { "pt-br", "en" };
    extra.clear();

    std::error_code ec;
    for (std::filesystem::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec))
    {
        const auto& path = it->path();
        if (Lower(path.extension().string()) != ".json") continue;
        const std::string lang = Lower(path.stem().string());

        std::ifstream file(path);
        Json::Value value;
        Json::Reader reader;
        if (!reader.parse(file, value, false) || !value.isObject()) continue;

        for (const auto& key : value.getMemberNames())
            if (value[key].isString()) extra[lang][key] = value[key].asString();
        if (lang != "pt-br" && lang != "en") available.push_back(lang);
    }
}

const char* Localization::Get(const char* pt, const char* en)
{
    auto lang = extra.find(current);
    if (lang != extra.end())
    {
        // "English|Portugues": textos iguais em ingles com traducoes diferentes
        auto line = lang->second.find(std::string(en) + "|" + pt);
        if (line == lang->second.end()) line = lang->second.find(en);
        if (line != lang->second.end()) return line->second.c_str();
    }
    return current == "pt-br" ? pt : en;
}
