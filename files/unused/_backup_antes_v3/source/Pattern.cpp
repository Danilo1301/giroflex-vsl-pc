#include "Pattern.h"

Pattern::Pattern(std::string name)
{
	this->name = name;
}

PatternStep* Pattern::AddStep(std::vector<int> values, int duration)
{
	PatternStep* step = new PatternStep();
	for (size_t i = 0; i < values.size(); i++)
	{
		step->values.push_back(values[i]);
	}
	step->duration = duration;
	steps.push_back(step);
	return step;
}

int Pattern::GetMaxTime()
{
	int time = 0;
	for (PatternStep* step : steps) time += step->duration;
	return time;
}

bool Pattern::HasCustomColors() const
{
	for (auto step : steps)
		if (step->useCustomLedColor) return true;
	return false;
}

Json::Value Pattern::ToJSON()
{
	Json::Value value = Json::objectValue;
	//value["name"] = name;

	value["steps"] = Json::arrayValue;
	for (auto step : steps) {
		Json::Value stepValue;
		stepValue["duration"] = step->duration;

		stepValue["data"] = Json::arrayValue;
		for (auto val : step->values)
		{
			stepValue["data"].append(val);
		}

		// So grava as cores quando o pattern e multicor: patterns antigos continuam
		// com o mesmo arquivo de antes (e continuam abrindo em versoes antigas do mod).
		if (step->useCustomLedColor)
		{
			stepValue["useCustomLedColor"] = true;

			stepValue["ledColors"] = Json::arrayValue;
			for (auto& led : step->ledColors)
			{
				Json::Value ledValue = Json::objectValue;
				ledValue["coronaColor"] = ColorToJSON(led.coronaColor);
				ledValue["ledColor"] = ColorToJSON(led.ledColor);
				ledValue["whiteCoronaColor"] = ColorToJSON(led.whiteCoronaColor);
				stepValue["ledColors"].append(ledValue);
			}
		}

		value["steps"].append(stepValue);
	}

	return value;
}

void Pattern::FromJSON(Json::Value value)
{
	name = fileName;

	for (int step_i = 0; step_i < (int)value["steps"].size(); step_i++)
	{
		Json::Value step = value["steps"][step_i];

		int duration = step["duration"].asInt();

		if (duration <= 0) continue;

		std::vector<int> values;
		for (int val_i = 0; val_i < (int)step["data"].size(); val_i++)
		{
			values.push_back(step["data"][val_i].asInt());
		}

		PatternStep* patternStep = AddStep(values, duration);

		// ------------------------------------------------------------
		// Multicor (formato do mobile / giroflex-pattern-editor)
		// ------------------------------------------------------------

		// campos "globais" (formato antigo do mobile)
		patternStep->useCustomColor = ValidateValue(step["useCustomColor"], false).asBool();
		patternStep->customColor = ColorFromJSONFlexible(step["customColor"], CRGBA(255, 255, 255, 255));
		patternStep->useCustomLedColor = ValidateValue(step["useCustomLedColor"], false).asBool();
		patternStep->useCustomWhiteCoronaColor = ValidateValue(step["useCustomWhiteCoronaColor"], false).asBool();
		patternStep->customWhiteCoronaColor = ColorFromJSONFlexible(step["customWhiteCoronaColor"], CRGBA(0, 0, 0, 0));
		CRGBA customLedColor = ColorFromJSONFlexible(step["customLedColor"], CRGBA(255, 255, 255, 255));

		if (step["ledColors"].isArray())
		{
			// Pattern NOVO: cores individuais por luz.
			// ATENCAO: o mobile grava "ledColors" (com cores padrao) em TODO step, mesmo nos patterns
			// normais. Quem decide se as cores valem e a flag "useCustomLedColor" -- igual ao mobile.
			for (int led_i = 0; led_i < (int)step["ledColors"].size(); led_i++)
			{
				Json::Value ledValue = step["ledColors"][led_i];

				PatternLedColor led;
				led.coronaColor = ColorFromJSONFlexible(ledValue["coronaColor"], led.coronaColor);
				led.ledColor = ColorFromJSONFlexible(ledValue["ledColor"], led.ledColor);
				led.whiteCoronaColor = ColorFromJSONFlexible(ledValue["whiteCoronaColor"], led.whiteCoronaColor);
				patternStep->ledColors.push_back(led);
			}
		}
		else if (patternStep->useCustomColor || patternStep->useCustomLedColor || patternStep->useCustomWhiteCoronaColor)
		{
			// Pattern ANTIGO do mobile: converte as cores globais do step para cores por luz
			patternStep->ledColors.assign(values.size(), PatternLedColor());

			for (auto& led : patternStep->ledColors)
			{
				if (patternStep->useCustomColor)
					led.coronaColor = patternStep->customColor;

				if (patternStep->useCustomLedColor)
					led.ledColor = customLedColor;

				if (patternStep->useCustomWhiteCoronaColor)
					led.whiteCoronaColor = patternStep->customWhiteCoronaColor;
			}

			// liga o modo "cores individuais" (igual ao mobile)
			patternStep->useCustomLedColor = true;
		}
	}
}
