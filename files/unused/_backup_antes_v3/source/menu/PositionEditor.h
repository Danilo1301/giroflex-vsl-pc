#pragma once

#include "Menu.h"

class PositionEditor {
public:
	static bool m_Visible;
	static CVector* m_Value;

	// Velocidade de mover pontos/grupos (multiplicador; 1.0 = padrao). Configuravel em Settings.
	static float m_MoveSpeed;

	static void Update();
	static void Draw();
	static void Toggle(CVector* value);
};