#pragma once

#include "LightGroup.h"

using LightGroupList = std::vector<std::unique_ptr<LightGroup>>;

// Grupos de luzes por modelo de viatura
class LightGroups {
public:
    static std::map<int, LightGroupList> byModel;

    static LightGroupList& Get(int modelId) { return byModel[modelId]; }
    static bool Has(int modelId);
    static LightGroup* Add(int modelId);
    static LightGroup* Duplicate(int modelId, int index);
    static void Remove(int modelId, int index);
    static int SlotCount(int modelId, int slot);
    static void Clear() { byModel.clear(); }
};
