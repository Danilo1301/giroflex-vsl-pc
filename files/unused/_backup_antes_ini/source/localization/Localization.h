#pragma once

#include <map>
#include <string>
#include <vector>

// Textos do menu: portugues e ingles embutidos. Outros idiomas podem ser
// adicionados em data/localization/<nome>.json  { "English text": "traducao" }
class Localization {
public:
    static std::string current;
    static std::vector<std::string> available;

    static void Load(const std::string& dir);
    static const char* Get(const char* pt, const char* en);

private:
    static std::map<std::string, std::map<std::string, std::string>> extra;
};

#define TR(pt, en) Localization::Get(pt, en)
