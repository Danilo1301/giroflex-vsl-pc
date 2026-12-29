#include "WindowLightbarLed.h"

#include "WindowLightGroup.h"
#include "WindowMain.h"

#include "../menu/Menu.h"
#include "../menu/TextEditor.h"

#include "../localization/Localization.h"

void WindowLightbarLed::Create()
{
	CVehicle* veh = WindowMain::m_Vehicle;
	auto lightGroup = WindowLightGroup::m_LightGroup;

	auto window = Menu::AddWindow(Menu::m_DefaultWindowTitle, "LightGroups > " + lightGroup->name + " > Lightbar settings");

	auto useLightbarLeds = window->AddCheckBox(Localization::GetLine("use_lightbar_leds"), &lightGroup->lightbarSettings.useLightbarLeds);

	auto buttonLedPrefix = window->AddButton(Localization::GetLine("edit_led_prefix"));
	buttonLedPrefix->AddTextStr(&lightGroup->lightbarSettings.object_prefix, CVector2D(10, 0));
	buttonLedPrefix->m_OnClick = [lightGroup]() {
		TextEditor::Open(Localization::GetLine("edit_led_prefix"), false, &lightGroup->lightbarSettings.object_prefix);
	};

	// LED 3D: o ponto N procura lightbar-led-(N + ID inicial). Ex.: parte de tras com LEDs 10 a 20 -> ID inicial 10
	auto startIndex = window->AddNumberRange(Localization::GetLine("lightbar_led_start_index"), &lightGroup->lightbarSettings.startIndex, 0, 9999);

	// LEDs normais: led-N
	auto useNormalLeds = window->AddCheckBox(Localization::GetLine("use_normal_leds"), &lightGroup->lightbarSettings.useNormalLeds);
	auto normalStartIndex = window->AddNumberRange(Localization::GetLine("normal_led_start_index"), &lightGroup->lightbarSettings.normalStartIndex, 0, 9999);

	// cor do LED aceso: 1 = esquerda, 2 = direita, 3 = meio
	auto addLedColorButton = [window, lightGroup](const char* key, CRGBA* color) {
		auto button = window->AddButton(Localization::GetLine(key));
		button->AddColorIndicator(color, CVector2D(20, 0));
		button->m_OnClick = [window, color]() {
			Menu::CreateColorPickerWindow(color, [window]() {
				Menu::m_ActiveWindow = window;
			});
		};
	};

	addLedColorButton("led_on_color", &lightGroup->lightbarSettings.ledOnColor);
	addLedColorButton("led_on_color_2", &lightGroup->lightbarSettings.ledOnColor2);
	addLedColorButton("led_on_color_3", &lightGroup->lightbarSettings.ledOnColor3);
	addLedColorButton("led_off_color", &lightGroup->lightbarSettings.ledOffColor);

	auto buttonBack = window->AddButton(Localization::GetLine("back"));
	buttonBack->m_OnClick = [window]() {
		Menu::RemoveWindow(window);
		WindowLightGroup::CreateEditLightGroup();
	};
	window->SetBackButton(buttonBack);
}