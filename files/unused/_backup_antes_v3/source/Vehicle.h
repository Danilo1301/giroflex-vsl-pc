#pragma once

#include "pch.h"
#include "PatternLoop.h"
#include "LightGroup.h"
#include "VehiclePatternData.h"

// Estado de execucao de um objeto que gira (rotator) -- nao e salvo
struct PointRotateRuntime {
	bool valid = false;         // o objeto foi encontrado e esta girando
	float roll = 0.0f;          // angulo atual do objeto (radianos), usado para a corona acompanhar o giro
	bool oscForward = true;
	bool oscInitialized = false;
	float oscAngle = 0.0f;
	bool originalSaved = false;
	RwMatrix original;
	eRotateMode lastMode = eRotateMode::CONTINUOUS;
};

class Vehicle {
public:
	static float m_MatAmbient;
	static int m_LightIdOffset;
	static float m_SideLightsVisibleRange; // graus: alcance de visibilidade das luzes com direcao "lados"

	std::map<Point*, PointRotateRuntime> m_RotateRuntime;

	CVehicle* m_Vehicle;

	std::map<LightGroup*, VehiclePatternData*> m_LightGroupData;

	Vehicle(CVehicle* veh);

	bool m_PrevLightState = false;
	bool m_PrevSirenState = false;
	float m_RotateShadowAngle = 0;

	void Update();
	void UpdateSirenState();
	void Draw();
	void DrawDebug();
	void DrawFrames();
	void DrawPoints();
	void Destroy();

	void ResetObjectRotation(std::string object);
	void GoToNextLightGroupPattern(LightGroup* lightGroup);
	bool GetSirenState();

	void RenderBefore();
	void RenderAfter();

	void RenderShadows();

	void UpdateVehicleMaterial(RpMaterial* material, std::string frameName);
	void SetAllLightGroupState(bool enabled);

	void CheckForLightGroups();
	void UpdatePatternAndSteps();

	void RegisterCoronas();

	void RemoveLightGroupDatas(); //not used
};