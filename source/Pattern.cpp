#include "pch.h"
#include "Pattern.h"

bool Pattern::HasColors() const
{
    for (const auto& s : steps)
        if (s.useCustomLedColor || s.useCustomColor) return true;
    return false;
}

bool Pattern::FromJSON(const Json::Value& value)
{
    steps.clear();
    if (!value.isObject() || !value["steps"].isArray()) return false;

    for (const auto& j : value["steps"])
    {
        if (!j.isObject()) continue;

        PatternStep step;
        JsonReader r{ j };
        r("duration", step.duration);
        if (step.duration <= 0) continue;

        if (j["data"].isArray())
            for (const auto& d : j["data"])
            {
                int v = 0;
                FromJson(d, v);
                step.data.push_back(v);
            }

        r("useCustomColor", step.useCustomColor);
        r("customColor", step.customColor);
        r("useCustomLedColor", step.useCustomLedColor);
        r("customLedColor", step.customLedColor);
        r("useCustomWhiteCoronaColor", step.useCustomWhiteColor);
        r("customWhiteCoronaColor", step.customWhiteColor);

        if (j["ledColors"].isArray() && !j["ledColors"].empty())
        {
            for (const auto& l : j["ledColors"])
            {
                LedColor c;
                JsonReader lr{ l };
                lr("coronaColor", c.corona);
                lr("ledColor", c.led);
                lr("whiteCoronaColor", c.white);
                step.ledColors.push_back(c);
            }
        }

        steps.push_back(step);
    }

    return !steps.empty();
}
