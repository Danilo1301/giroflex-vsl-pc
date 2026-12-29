#pragma once

#include "pch.h"

// Leitura/escrita de JSON a partir de uma unica lista de campos.
// Cada classe declara "template <class V> void Fields(V& v)" e o mesmo codigo
// serve para carregar (JsonReader) e salvar (JsonWriter).
// A leitura nunca lanca excecao: campo ausente ou com tipo errado mantem o padrao.

inline Json::Value ToJson(const CRGBA& c)
{
    Json::Value v(Json::objectValue);
    v["r"] = c.r; v["g"] = c.g; v["b"] = c.b; v["a"] = c.a;
    return v;
}

inline Json::Value ToJson(const CVector& p)
{
    Json::Value v(Json::objectValue);
    v["x"] = p.x; v["y"] = p.y; v["z"] = p.z;
    return v;
}

inline void FromJson(const Json::Value& v, bool& out)
{
    if (v.isBool()) out = v.asBool();
    else if (v.isNumeric()) out = v.asDouble() != 0.0;
}
inline void FromJson(const Json::Value& v, int& out)
{
    if (v.isNumeric() || v.isBool()) out = (int)Clamp(v.asDouble(), -2000000000.0, 2000000000.0);
}
inline void FromJson(const Json::Value& v, float& out) { if (v.isNumeric()) out = v.asFloat(); }
inline void FromJson(const Json::Value& v, std::string& out) { if (v.isString()) out = v.asString(); }
inline void FromJson(const Json::Value& v, CRGBA& out)
{
    if (!v.isObject()) return;
    int r = out.r, g = out.g, b = out.b, a = 255;
    FromJson(v["r"], r); FromJson(v["g"], g); FromJson(v["b"], b); FromJson(v["a"], a);
    out.r = (unsigned char)Clamp(r, 0, 255);
    out.g = (unsigned char)Clamp(g, 0, 255);
    out.b = (unsigned char)Clamp(b, 0, 255);
    out.a = (unsigned char)Clamp(a, 0, 255);
}
inline void FromJson(const Json::Value& v, CVector& out)
{
    if (!v.isObject()) return;
    FromJson(v["x"], out.x); FromJson(v["y"], out.y); FromJson(v["z"], out.z);
}

inline Json::Value ToJson(const std::vector<CRGBA>& list)
{
    Json::Value v(Json::arrayValue);
    for (const CRGBA& c : list) v.append(ToJson(c));
    return v;
}
inline void FromJson(const Json::Value& v, std::vector<CRGBA>& out)
{
    if (!v.isArray() || v.empty()) return;
    out.clear();
    for (const auto& j : v)
    {
        if (out.size() >= 24) break;
        CRGBA c(255, 255, 255, 255);
        FromJson(j, c);
        out.push_back(c);
    }
}

struct JsonReader {
    const Json::Value& json;

    template <class T> void operator()(const char* key, T& value)
    {
        if (json.isObject() && json.isMember(key)) FromJson(json[key], value);
    }
    template <class E> void Enum(const char* key, E& value, int max)
    {
        int i = (int)value;
        (*this)(key, i);
        value = (E)Clamp(i, 0, max);
    }
};

struct JsonWriter {
    Json::Value& json;

    void operator()(const char* key, bool& v) { json[key] = v; }
    void operator()(const char* key, int& v) { json[key] = v; }
    void operator()(const char* key, float& v) { json[key] = v; }
    void operator()(const char* key, std::string& v) { json[key] = v; }
    void operator()(const char* key, CRGBA& v) { json[key] = ToJson(v); }
    void operator()(const char* key, CVector& v) { json[key] = ToJson(v); }
    void operator()(const char* key, std::vector<CRGBA>& v) { json[key] = ToJson(v); }
    template <class E> void Enum(const char* key, E& value, int) { json[key] = (int)value; }
};

// ---- settings.ini: "chave = valor"; cor = r,g,b,a; lista de cores separada por "|" ----

inline std::string Trim(const std::string& text)
{
    const size_t first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return "";
    return text.substr(first, text.find_last_not_of(" \t\r\n") - first + 1);
}

inline std::string IniColor(const CRGBA& c)
{
    return std::to_string(c.r) + "," + std::to_string(c.g) + "," + std::to_string(c.b) + "," + std::to_string(c.a);
}

inline bool ParseIniColor(const std::string& text, CRGBA& out)
{
    int r = 0, g = 0, b = 0, a = 255;
    if (std::sscanf(text.c_str(), " %d , %d , %d , %d", &r, &g, &b, &a) < 3) return false;
    out.r = (unsigned char)Clamp(r, 0, 255);
    out.g = (unsigned char)Clamp(g, 0, 255);
    out.b = (unsigned char)Clamp(b, 0, 255);
    out.a = (unsigned char)Clamp(a, 0, 255);
    return true;
}

// chaves em minusculo; chave ausente ou valor invalido mantem o que ja estava
struct IniReader {
    const std::map<std::string, std::string>& values;

    const std::string* Find(const char* key) const
    {
        const auto it = values.find(Lower(key));
        return it == values.end() ? nullptr : &it->second;
    }
    bool Number(const char* key, double& out) const
    {
        const std::string* text = Find(key);
        if (!text) return false;
        char* end = nullptr;
        const double value = std::strtod(text->c_str(), &end);
        if (end == text->c_str() || value != value) return false;
        out = Clamp(value, -2000000000.0, 2000000000.0);
        return true;
    }
    void operator()(const char* key, bool& v) const
    {
        const std::string* text = Find(key);
        if (!text) return;
        const std::string word = Lower(Trim(text->substr(0, text->find_first_of(";#"))));
        if (word == "true") v = true;
        else if (word == "false") v = false;
        else { double n; if (Number(key, n)) v = n != 0.0; }
    }
    void operator()(const char* key, int& v) const { double n; if (Number(key, n)) v = (int)n; }
    void operator()(const char* key, float& v) const { double n; if (Number(key, n)) v = (float)n; }
    void operator()(const char* key, std::string& v) const { if (const std::string* text = Find(key)) v = *text; }
    void operator()(const char* key, CRGBA& v) const { if (const std::string* text = Find(key)) ParseIniColor(*text, v); }
    void operator()(const char* key, std::vector<CRGBA>& v) const
    {
        const std::string* text = Find(key);
        if (!text) return;
        std::vector<CRGBA> list;
        std::stringstream stream(*text);
        std::string item;
        while (list.size() < 24 && std::getline(stream, item, '|'))
        {
            CRGBA c(255, 255, 255, 255);
            if (ParseIniColor(item, c)) list.push_back(c);
        }
        if (!list.empty()) v = list;
    }
};

struct IniWriter {
    std::string& out;

    void Line(const char* key, const std::string& value) { out += std::string(key) + " = " + value + "\r\n"; }
    void operator()(const char* key, bool& v) { Line(key, v ? "true" : "false"); }
    void operator()(const char* key, int& v) { Line(key, std::to_string(v)); }
    void operator()(const char* key, float& v)
    {
        char text[32];
        std::snprintf(text, sizeof(text), "%.7g", v);
        Line(key, text);
    }
    void operator()(const char* key, std::string& v) { Line(key, v); }
    void operator()(const char* key, CRGBA& v) { Line(key, IniColor(v)); }
    void operator()(const char* key, std::vector<CRGBA>& v)
    {
        std::string text;
        for (const CRGBA& c : v) text += (text.empty() ? "" : " | ") + IniColor(c);
        Line(key, text);
    }
};
