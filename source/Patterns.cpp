#include "pch.h"
#include "Patterns.h"

std::vector<std::unique_ptr<Pattern>> Patterns::list;

Pattern* Patterns::Add(const std::string& name, const Json::Value& value)
{
    if (Find(name)) return nullptr;

    auto pattern = std::make_unique<Pattern>();
    pattern->name = name;
    if (!pattern->FromJSON(value))
    {
        LOG("Pattern invalido ou sem passos: " << name);
        return nullptr;
    }
    list.push_back(std::move(pattern));
    return list.back().get();
}

Pattern* Patterns::Find(const std::string& name)
{
    for (auto& p : list)
        if (SameText(p->name, name)) return p.get();
    return nullptr;
}

std::vector<Pattern*> Patterns::Compatible(int size)
{
    std::vector<Pattern*> out;
    for (auto& p : list)
        if (p->Size() == size) out.push_back(p.get());
    return out;
}

void Patterns::Sort()
{
    // ordem natural: "2_lights-1" antes de "10_lights-1"
    std::sort(list.begin(), list.end(), [](const std::unique_ptr<Pattern>& a, const std::unique_ptr<Pattern>& b) {
        if (a->Size() != b->Size()) return a->Size() < b->Size();
        if (a->name.size() != b->name.size()) return a->name.size() < b->name.size();
        return Lower(a->name) < Lower(b->name);
    });
}
