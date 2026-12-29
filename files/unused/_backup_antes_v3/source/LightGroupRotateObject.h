#pragma once

#include "pch.h"

enum class eRotateObjectAxis {
	X,
	Y,
	Z
};

enum class eRotateMode {
	CONTINUOUS,
	OSCILLATE
};

struct LightGroupRotateObject {
	bool rotate = false;
	bool rotateAlways = false;
	float speed = 1.0f;
	eRotateObjectAxis axis = eRotateObjectAxis::Z;

	// --- rotator (igual ao mobile) ---
	// Nome do objeto que gira. Vazio = usa o "object" do ponto (comportamento antigo).
	std::string object = "";
	// Ajuste (radianos) da direcao em que a corona "aponta" em relacao ao objeto que gira
	float directionFix = 0.0f;
	eRotateMode mode = eRotateMode::CONTINUOUS;
	// Usado no modo OSCILLATE: angulo maximo (graus) para cada lado
	float oscillationAngle = 90.0f;
};
