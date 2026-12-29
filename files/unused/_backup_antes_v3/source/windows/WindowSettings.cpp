#include "WindowSettings.h"
#include "WindowMain.h"

#include "../Vehicle.h"

#include "../menu/Menu.h"
#include "../menu/PositionEditor.h"
#include "../localization/Localization.h"

void WindowSettings::CreateSettings() {
	auto window = Menu::AddWindow(Menu::m_DefaultWindowTitle, Localization::GetLine("main_settings"));

	auto matAmbient = window->AddNumberRange(Localization::GetLine("settings_material_ambient"), &Vehicle::m_MatAmbient, 0.0f, 20.0f);
	matAmbient->m_AddBy = 0.1f;

	auto lightIdOffset = window->AddNumberRange("Light ID offset", &Vehicle::m_LightIdOffset, 0, 999999);
	lightIdOffset->m_HoldToChange = true;

	auto moveSpeed = window->AddNumberRange(Localization::GetLine("settings_move_speed"), &PositionEditor::m_MoveSpeed, 0.1f, 10.0f);
	moveSpeed->m_AddBy = 0.1f;

	auto sideRange = window->AddNumberRange(Localization::GetLine("settings_side_lights_range"), &Vehicle::m_SideLightsVisibleRange, 10.0f, 170.0f);
	sideRange->m_AddBy = 5.0f;

	auto buttonBack = window->AddButton(Localization::GetLine("back"));
	buttonBack->m_OnClick = [window]() {
		Menu::RemoveWindow(window);
		WindowMain::CreateMain();
	};
	window->SetBackButton(buttonBack);
}