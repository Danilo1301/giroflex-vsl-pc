#pragma once

#include <map>
#include <string>
#include <vector>

// Textos do menu: data/localization/<nome>.json  { "English text": "traducao" }
// pt-br e en tambem sao embutidos (usados se o arquivo ou a linha faltar).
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
