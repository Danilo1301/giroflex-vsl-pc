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
