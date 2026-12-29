#pragma once

#include "pch.h"
#include "Config.h"
#include "imgui.h"
#include "EditorState.h"
#include "LightGroups.h"
#include "Settings.h"
#include "Vehicles.h"
#include "localization/Localization.h"
#include "menu/Menu.h"
#include "menu/item/Widgets.h"

#include "windows/WindowController.h"
#include "windows/WindowCorona.h"
#include "windows/WindowEditingOptions.h"
#include "windows/WindowHandset.h"
#include "windows/WindowLightGroup.h"
#include "windows/WindowLightbarLed.h"
#include "windows/WindowLightgroupMenu.h"
#include "windows/WindowMain.h"
#include "windows/mobile/WindowMobile.h"
#include "windows/mobile/WindowMobilePanel.h"
#include "windows/WindowPoint.h"
#include "windows/WindowReflection.h"
#include "windows/WindowRotateObject.h"
#include "windows/WindowSelectPattern.h"
#include "windows/WindowSettings.h"
#include "windows/WindowShadow.h"
#include "windows/WindowSound.h"
#include "windows/WindowWhiteCorona.h"

// Lista os dummies/objetos do modelo para as coronas acompanharem
inline void DummyCombo(const char* label, Vehicle* vehicle, std::string& value, const char* none)
{
    if (ImGui::BeginCombo(label, value.empty() ? none : value.c_str()))
    {
        if (ImGui::Selectable(none, value.empty())) value.clear();
        for (const std::string& name : vehicle->FrameNames())
            if (ImGui::Selectable(name.c_str(), name == value)) value = name;
        ImGui::EndCombo();
    }
    if (!value.empty() && !vehicle->FindFrame(value))
        ImGui::TextWrapped("%s", TR("Este objeto nao existe no modelo desta viatura.",
            "This object is not in this vehicle's model."));
}
