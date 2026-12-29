#include "WindowWhiteCorona.h"
#include "WindowPoint.h"
#include "WindowLightGroup.h"
#include "WindowMain.h"

#include "../menu/Menu.h"
#include "../menu/PositionEditor.h"

#include "../localization/Localization.h"

#include <memory>

int WindowWhiteCorona::m_SelectedDot = 1;

static void ClampSelectedDot(Point* point)
{
	int total = point->GetTotalWhiteCoronaCount();
	if (total < 1) total = 1;
	if (WindowWhiteCorona::m_SelectedDot < 1) WindowWhiteCorona::m_SelectedDot = 1;
	if (WindowWhiteCorona::m_SelectedDot > total) WindowWhiteCorona::m_SelectedDot = total;
}

void WindowWhiteCorona::Create()
{
	auto lightGroup = WindowLightGroup::m_LightGroup;
	auto point = WindowPoint::m_Point;

	point->EnsureWhiteCoronaCount();
	if ((int)point->whiteCoronaOffsets.size() != point->GetTotalWhiteCoronaCount())
		point->ApplyWhitePointLineLayout();
	ClampSelectedDot(point);

	auto window = Menu::AddWindow(Menu::m_DefaultWindowTitle, "LightGroups > " + lightGroup->name + " > Points > " + Localization::GetLine("edit_white_dots"));

	// ---- cor e tamanho individuais ----
	window->AddCheckBox(Localization::GetLine("use_custom_white_corona_color"), &point->useCustomWhiteCoronaColor);

	auto buttonColor = window->AddButton(Localization::GetLine("custom_white_corona_color"));
	buttonColor->AddColorIndicator(&point->customWhiteCoronaColor, CVector2D(20, 0));
	buttonColor->m_OnClick = [window, point]() {
		Menu::CreateColorPickerWindow(&point->customWhiteCoronaColor, [window]() {
			Menu::m_ActiveWindow = window;
		});
	};

	auto scale = window->AddNumberRange(Localization::GetLine("white_corona_point_scale"), &point->whiteCoronaScale, 0.0f, 5.0f);
	scale->m_AddBy = 0.05f;

	// ---- layout: quantidade x linhas ----
	auto count = window->AddNumberRange(Localization::GetLine("white_corona_count"), &point->whiteCoronaCount, 1, 100);

	static int axisVal;
	axisVal = point->whiteAxis;
	auto axis = window->AddOptions(Localization::GetLine("white_corona_axis"), &axisVal);
	axis->AddOption(Localization::GetLine("axis_horizontal"), 0);
	axis->AddOption(Localization::GetLine("axis_vertical"), 1);
	axis->AddOption(Localization::GetLine("axis_front"), 2);

	auto distance = window->AddNumberRange(Localization::GetLine("white_corona_distance"), &point->whiteDistance, 0.0f, 2.0f);
	distance->m_AddBy = 0.01f;

	auto rotZ = window->AddNumberRange(Localization::GetLine("white_corona_rotation"), &point->whiteRotation, -360.0f, 360.0f);
	rotZ->m_AddBy = 5.0f;

	auto rotX = window->AddNumberRange(Localization::GetLine("white_corona_rotation_x"), &point->whiteRotationX, -360.0f, 360.0f);
	rotX->m_AddBy = 5.0f;

	auto lines = window->AddNumberRange(Localization::GetLine("white_corona_lines"), &point->whiteLineCount, 1, 20);

	auto lineSpacing = window->AddNumberRange(Localization::GetLine("white_corona_line_spacing"), &point->whiteLineSpacing, 0.0f, 2.0f);
	lineSpacing->m_AddBy = 0.01f;

	static int inclinationVal;
	inclinationVal = point->whiteLineInclination;
	auto inclination = window->AddOptions(Localization::GetLine("white_corona_inclination"), &inclinationVal);
	inclination->AddOption(Localization::GetLine("inclination_none"), 0);
	inclination->AddOption(Localization::GetLine("inclination_front"), 1);
	inclination->AddOption(Localization::GetLine("inclination_sides"), 2);

	auto inclinationDist = window->AddNumberRange(Localization::GetLine("white_corona_inclination_dist"), &point->whiteLineInclinationDist, -2.0f, 2.0f);
	inclinationDist->m_AddBy = 0.01f;

	// ---- escolher e mover cada ponto branco (total = quantidade x linhas) ----
	auto selected = window->AddNumberRange(Localization::GetLine("white_corona_selected"), &m_SelectedDot, 1, point->GetTotalWhiteCoronaCount());

	// qualquer mudanca de layout regenera a grade e ajusta o seletor
	auto relayout = [point, selected]() {
		point->ApplyWhitePointLineLayout();
		selected->m_Max = point->GetTotalWhiteCoronaCount();
		ClampSelectedDot(point);
	};

	count->m_OnChange = relayout;
	distance->m_OnChange = relayout;
	rotZ->m_OnChange = relayout;
	rotX->m_OnChange = relayout;
	lines->m_OnChange = relayout;
	lineSpacing->m_OnChange = relayout;
	inclinationDist->m_OnChange = relayout;
	axis->m_OnChange = [point, relayout]() {
		point->whiteAxis = axisVal;
		relayout();
	};
	inclination->m_OnChange = [point, relayout]() {
		point->whiteLineInclination = inclinationVal;
		relayout();
	};

	auto buttonMove = window->AddButton(Localization::GetLine("white_corona_move"));
	buttonMove->m_OnClick = [point]() {
		point->EnsureWhiteCoronaCount();
		if ((int)point->whiteCoronaOffsets.size() != point->GetTotalWhiteCoronaCount())
			point->ApplyWhitePointLineLayout();

		int total = (int)point->whiteCoronaOffsets.size();
		if (total < 1) return;

		int idx = std::clamp(m_SelectedDot - 1, 0, total - 1);
		PositionEditor::Toggle(&point->whiteCoronaOffsets[(size_t)idx]);
	};

	// ---- copiar o layout para outras luzes / grupos ----
	auto buttonStandardize = window->AddButton(Localization::GetLine("white_corona_standardize"));
	buttonStandardize->m_OnClick = [window]() {
		Menu::RemoveWindow(window);
		CreateStandardize();
	};

	auto buttonSync = window->AddButton(Localization::GetLine("white_corona_sync"));
	buttonSync->m_OnClick = [window]() {
		Menu::RemoveWindow(window);
		CreateSyncGroups();
	};

	auto buttonBack = window->AddButton(Localization::GetLine("back"));
	buttonBack->m_OnClick = [window]() {
		Menu::RemoveWindow(window);
		WindowPoint::CreateEditPoint();
	};
	window->SetBackButton(buttonBack);
}

void WindowWhiteCorona::CreateStandardize()
{
	auto lightGroup = WindowLightGroup::m_LightGroup;
	auto point = WindowPoint::m_Point;

	auto window = Menu::AddWindow(Menu::m_DefaultWindowTitle, Localization::GetLine("white_corona_standardize"));

	const size_t n = lightGroup->points.size();
	std::shared_ptr<bool[]> marks(new bool[n + 2]());
	bool* invertX = &marks[n];
	bool* invertY = &marks[n + 1];

	for (size_t i = 0; i < n; i++)
	{
		if (lightGroup->points[i] == point) continue;
		window->AddCheckBox(Localization::GetLine("light_word") + " " + std::to_string(i + 1), &marks[i]);
	}

	window->AddCheckBox(Localization::GetLine("invert_x"), invertX);
	window->AddCheckBox(Localization::GetLine("invert_y"), invertY);

	auto buttonAll = window->AddButton(Localization::GetLine("select_all"));
	buttonAll->m_OnClick = [marks, n]() {
		for (size_t i = 0; i < n; i++) marks[i] = true;
	};

	auto buttonApply = window->AddButton(Localization::GetLine("white_corona_apply"));
	buttonApply->m_OnClick = [window, lightGroup, point, marks, n, invertX, invertY]() {
		point->EnsureWhiteCoronaCount();

		// se a grade ainda esta toda zerada, gera antes de copiar
		bool any = false;
		for (auto& o : point->whiteCoronaOffsets)
			if (o.x != 0.0f || o.y != 0.0f || o.z != 0.0f) { any = true; break; }
		if (!any && point->whiteCoronaCount > 1) point->ApplyWhitePointLineLayout();

		for (size_t i = 0; i < n && i < lightGroup->points.size(); i++)
		{
			if (!marks[i]) continue;
			Point* dst = lightGroup->points[i];
			if (!dst || dst == point) continue;

			dst->CopyWhiteLayoutFrom(point);

			if (*invertX || *invertY)
			{
				for (auto& o : dst->whiteCoronaOffsets)
					o = CVector(*invertX ? -o.x : o.x, *invertY ? -o.y : o.y, o.z);
			}
		}

		Menu::RemoveWindow(window);
		Create();
	};

	auto buttonBack = window->AddButton(Localization::GetLine("back"));
	buttonBack->m_OnClick = [window]() {
		Menu::RemoveWindow(window);
		Create();
	};
	window->SetBackButton(buttonBack);
}

void WindowWhiteCorona::CreateSyncGroups()
{
	auto lightGroup = WindowLightGroup::m_LightGroup;
	auto point = WindowPoint::m_Point;

	auto window = Menu::AddWindow(Menu::m_DefaultWindowTitle, Localization::GetLine("white_corona_sync"));

	auto groups = LightGroups::GetLightGroups(lightGroup->modelId);
	const size_t n = groups.size();
	std::shared_ptr<bool[]> marks(new bool[n + 1]());

	for (size_t i = 0; i < n; i++)
	{
		if (groups[i] == lightGroup) continue;
		window->AddCheckBox(Localization::GetLine("group_word") + " " + std::to_string(i + 1) + " - " + groups[i]->name, &marks[i]);
	}

	auto buttonApply = window->AddButton(Localization::GetLine("white_corona_apply"));
	buttonApply->m_OnClick = [window, groups, lightGroup, point, marks, n]() {
		point->EnsureWhiteCoronaCount();
		point->ApplyWhitePointLineLayout();

		for (size_t gi = 0; gi < n; gi++)
		{
			if (!marks[gi]) continue;
			LightGroup* dstGroup = groups[gi];
			if (!dstGroup || dstGroup == lightGroup) continue;

			for (auto dst : dstGroup->points)
				if (dst && dst != point) dst->CopyWhiteLayoutFrom(point);
		}

		Menu::RemoveWindow(window);
		Create();
	};

	auto buttonBack = window->AddButton(Localization::GetLine("back"));
	buttonBack->m_OnClick = [window]() {
		Menu::RemoveWindow(window);
		Create();
	};
	window->SetBackButton(buttonBack);
}
