#pragma once

#include "Pattern.h"

class Patterns {
public:
    static std::vector<std::unique_ptr<Pattern>> list;

    static void Clear() { list.clear(); }
    static Pattern* Add(const std::string& name, const Json::Value& value);
    static Pattern* Find(const std::string& name);
    static std::vector<Pattern*> Compatible(int size);
    static void Sort();
};
