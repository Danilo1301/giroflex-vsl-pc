#pragma once

#include "pch.h"

// Texturas de corona. O ID e o mesmo do mobile (coronaTexture / smallWhiteCoronaTexture):
// e o indice da textura de corona do proprio jogo.
//
//   0 - coronastar          1 - coronastar          2 - coronamoon
//   3 - coronareflect       4 - coronaheadlightline
//   5, 6, 7, 8              9 - coronaringb
namespace CoronaTextures {
	static const int MIN_ID = 0;
	static const int MAX_ID = 9;

	static int ClampId(int id) {
		if (id < MIN_ID) return MIN_ID;
		if (id > MAX_ID) return MAX_ID; // o mobile tem texturas extras (10-30) que nao existem no PC
		return id;
	}

	static std::string GetName(int id) {
		switch (id) {
		case 0: return "coronastar";
		case 1: return "coronastar";
		case 2: return "coronamoon";
		case 3: return "coronareflect";
		case 4: return "coronaheadlightline";
		case 9: return "coronaringb";
		}
		// IDs 5 a 8: nome da textura segundo o enum do jogo
		if (id == (int)eCoronaType::CORONATYPE_HEX) return "hex";
		if (id == (int)eCoronaType::CORONATYPE_CIRCLE) return "circle";
		if (id == (int)eCoronaType::CORONATYPE_RING) return "ring";
		if (id == (int)eCoronaType::CORONATYPE_TORUS) return "torus";
		if (id == (int)eCoronaType::CORONATYPE_STREAK) return "streak";
		return "";
	}

	static std::string GetLabel(int id) {
		std::string name = GetName(id);
		return name.empty() ? std::to_string(id) : (std::to_string(id) + " - " + name);
	}
}
