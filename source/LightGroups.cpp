#include "pch.h"
#include "LightGroups.h"
#include "Settings.h"

std::map<int, LightGroupList> LightGroups::byModel;

bool LightGroups::Has(int modelId)
{
    auto it = byModel.find(modelId);
    return it != byModel.end() && !it->second.empty();
}

LightGroup* LightGroups::Add(int modelId)
{
    auto group = std::make_unique<LightGroup>();
    group->name = "Luzes " + std::to_string(byModel[modelId].size() + 1);
    group->offset = CVector(0.0f, 0.0f, 1.0f);
    group->AddPoint();
    group->AddPoint();
    group->distance = 0.6f;
    if (g_Settings.defaultPatternsEnabled) group->UseAllPatterns();
    byModel[modelId].push_back(std::move(group));
    return byModel[modelId].back().get();
}

LightGroup* LightGroups::Duplicate(int modelId, int index)
{
    auto& list = byModel[modelId];
    if (index < 0 || index >= (int)list.size()) return nullptr;
    auto copy = std::make_unique<LightGroup>();
    copy->FromJSON(list[index]->ToJSON());
    copy->name += " (copia)";
    copy->sourceFile.clear();
    list.push_back(std::move(copy));
    return list.back().get();
}

void LightGroups::Remove(int modelId, int index)
{
    auto& list = byModel[modelId];
    if (index >= 0 && index < (int)list.size()) list.erase(list.begin() + index);
}

int LightGroups::SlotCount(int modelId, int slot)
{
    int n = 0;
    auto it = byModel.find(modelId);
    if (it == byModel.end()) return 0;
    for (auto& g : it->second)
        if (g->lightSlot == slot) n++;
    return n;
}
