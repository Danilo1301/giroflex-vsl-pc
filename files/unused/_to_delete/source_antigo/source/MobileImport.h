#pragma once

#include "pch.h"

class LightGroup;

// Leitura dos JSON do giroflex MOBILE no PC (conversao automatica para o formato do PC).
//
// Mobile: vehicles/<modelId>.json  ->  { "lightGroups": [ {...}, {...} ] }
// PC:     vehicles/<modelId>/lightgroups/<nome>.json  (um arquivo por grupo)
//
// Os patterns (patterns/<id>.json) tem o mesmo formato nos dois e ja sao lidos por Pattern::FromJSON.
namespace MobileImport {
	// true se o JSON de UM grupo esta no formato do mobile
	bool IsMobileLightGroupJSON(const Json::Value& value);

	// converte um grupo do mobile para o PC (lightGroup deve estar recem criado)
	void ReadLightGroup(LightGroup* lightGroup, const Json::Value& value);

	// converte o arquivo <modelId>.json do mobile; devolve quantos grupos foram criados
	int ImportVehicleFile(int modelId, const std::string& path);
}
