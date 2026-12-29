#include "WindowRotateObject.h"
#include "WindowMain.h"
#include "WindowLightGroup.h"
#include "WindowPoint.h"

#include "../Vehicles.h"

#include "../localization/Localization.h"
#include "../menu/Menu.h"
#include "../VehicleDummy.h"

LightGroupRotateObject* WindowRotateObject::m_LightGroupRotateObject = NULL;

void WindowRotateObject::Create() {
	CVehicle* veh = WindowMain::m_Vehicle;
	auto lightGroup = WindowLightGroup::m_LightGroup;

	auto window = Menu::AddWindow(Menu::m_DefaultWindowTitle, "LightGroups > " + lightGroup->name + " > Points > Rotate Object");

	auto buttonEnabled = window->AddCheckBox("Enable object rotation", &m_LightGroupRotateObject->rotate);

	auto buttonRotateAlways = window->AddCheckBox("Rotate always", &m_LightGroupRotateObject->rotateAlways);

	auto speed = window->AddNumberRange("Speed", &m_LightGroupRotateObject->speed, -50.0f, 50.0f);
	speed->m_AddBy = 0.01f;

	static int axisVal;
	axisVal = (int)m_LightGroupRotateObject->axis;
	auto optionsAxis = window->AddOptions("[-] Axis", &axisVal);
	optionsAxis->AddOption("X", (int)eRotateObjectAxis::X);
	optionsAxis->AddOption("Y", (int)eRotateObjectAxis::Y);
	optionsAxis->AddOption("Z", (int)eRotateObjectAxis::Z);
	optionsAxis->m_OnChange = []() {
		m_LightGroupRotateObject->axis = (eRotateObjectAxis)axisVal;

		Vehicles::GetVehicle(WindowMain::m_Vehicle)->ResetObjectRotation(m_LightGroupRotateObject->object.empty() ? WindowPoint::m_Point->object : m_LightGroupRotateObject->object);
	};

	// --- rotator (igual ao mobile) ---

	// objeto que gira (vazio = o objeto do ponto)
	auto buttonObjName = window->AddButton(Localization::GetLine("rotate_object_name"));
	buttonObjName->AddTextStr(&m_LightGroupRotateObject->object, CVector2D(10, 0));
	buttonObjName->m_OnClick = [window, veh]() {
		Vehicles::m_DrawVehicleFrames = true;

		auto window2 = Menu::AddWindow("", Localization::GetLine("rotate_object_name"));
		window2->m_Position.x += window2->m_Size.x + 5.0f;

		auto button = window2->AddButton("[None]");
		button->m_OnClick = [window, window2]() {
			m_LightGroupRotateObject->object = "";

			Menu::RemoveWindow(window2);
			Menu::m_ActiveWindow = window;
			Vehicles::m_DrawVehicleFrames = false;
		};

		auto frames = VehicleDummy::GetFramesOnVehicle(veh);
		for (auto frame : frames) {
			if (frame == veh->m_pRwClump->object.parent) continue;

			std::string frameName = GetFrameNodeName(frame);

			auto frameButton = window2->AddButton(frameName);
			frameButton->m_OnClick = [window, window2, frameName]() {
				m_LightGroupRotateObject->object = frameName;

				Menu::RemoveWindow(window2);
				Menu::m_ActiveWindow = window;
				Vehicles::m_DrawVehicleFrames = false;
			};
		}
	};

	auto directionFix = window->AddNumberRange(Localization::GetLine("rotate_direction_fix"), &m_LightGroupRotateObject->directionFix, -6.30f, 6.30f);
	directionFix->m_AddBy = 0.05f;

	static int modeVal;
	modeVal = (int)m_LightGroupRotateObject->mode;
	auto optionsMode = window->AddOptions(Localization::GetLine("rotate_mode"), &modeVal);
	optionsMode->AddOption(Localization::GetLine("rotate_mode_continuous"), (int)eRotateMode::CONTINUOUS);
	optionsMode->AddOption(Localization::GetLine("rotate_mode_oscillate"), (int)eRotateMode::OSCILLATE);
	optionsMode->m_OnChange = []() {
		m_LightGroupRotateObject->mode = (eRotateMode)modeVal;
	};

	auto oscAngle = window->AddNumberRange(Localization::GetLine("rotate_oscillation_angle"), &m_LightGroupRotateObject->oscillationAngle, 1.0f, 360.0f);
	oscAngle->m_AddBy = 1.0f;

	auto buttonBack = window->AddButton(Localization::GetLine("back"));
	buttonBack->m_OnClick = [window]() {
		Menu::RemoveWindow(window);
		WindowPoint::CreateEditPoint();
	};
	window->SetBackButton(buttonBack);
}