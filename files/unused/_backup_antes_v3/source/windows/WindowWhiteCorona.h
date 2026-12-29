#pragma once

#include "../LightGroups.h"

// Edicao do(s) ponto(s) branco(s) de UMA luz (igual a tela "editar pontos" do mobile)
class WindowWhiteCorona {
public:
	static int m_SelectedDot; // 1 = primeiro ponto branco

	static void Create();
	static void CreateStandardize(); // copiar o layout para outras luzes do grupo
	static void CreateSyncGroups();  // copiar o layout para as luzes de outros grupos
};
