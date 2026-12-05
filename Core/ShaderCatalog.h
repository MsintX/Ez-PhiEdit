#pragma once
// RPE shader parameter catalogue ported from PhiEdit-2573/src/models/rpe/effect.ts.
#include "RpeModel.h"
#include <algorithm>
#include <optional>
#include <string>
#include <string_view>
#include <stdexcept>
#include <vector>

namespace Ez::PhiEdit::Core
{
    struct ShaderVariableInfo final
    {
        std::string_view name;
        std::string_view type;
        ShaderVector value;
        std::optional<double> minimum;
        std::optional<double> maximum;
    };

    struct ShaderDefinition final
    {
        std::string_view name;
        std::vector<ShaderVariableInfo> variables;
    };

    inline const std::vector<ShaderDefinition>& ShaderCatalogue()
    {
        static const std::vector<ShaderDefinition> catalogue{
            {"chromatic", {{"sampleCount","float",3.0,1.0,64.0},{"power","float",0.01,std::nullopt,std::nullopt}}},
            {"circleBlur", {{"size","float",10.0,std::nullopt,std::nullopt}}},
            {"fisheye", {{"power","float",-0.1,std::nullopt,std::nullopt}}},
            {"glitch", {{"power","float",0.03,std::nullopt,std::nullopt},{"rate","float",0.6,0.0,1.0},{"speed","float",5.0,std::nullopt,std::nullopt},{"blockCount","float",30.5,std::nullopt,std::nullopt},{"colorRate","float",0.01,0.0,1.0}}},
            {"grayscale", {{"factor","float",1.0,std::nullopt,std::nullopt}}},
            {"noise", {{"seed","float",81.0,std::nullopt,std::nullopt},{"power","float",0.03,0.0,1.0}}},
            {"pixel", {{"size","float",10.0,std::nullopt,std::nullopt}}},
            {"radialBlur", {{"centerX","float",0.5,0.0,1.0},{"centerY","float",0.5,0.0,1.0},{"power","float",0.01,0.0,1.0},{"sampleCount","float",3.0,1.0,64.0}}},
            {"shockwave", {{"progress","float",0.2,0.0,1.0},{"centerX","float",0.5,0.0,1.0},{"centerY","float",0.5,0.0,1.0},{"width","float",0.1,std::nullopt,std::nullopt},{"distortion","float",0.8,std::nullopt,std::nullopt},{"expand","float",10.0,std::nullopt,std::nullopt}}},
            {"vignette", {{"color","float4",std::array<double,4>{0,0,0,1},std::nullopt,std::nullopt},{"extend","float",0.25,0.0,1.0},{"radius","float",15.0,std::nullopt,std::nullopt}}}
        };
        return catalogue;
    }

    inline const ShaderDefinition* FindShaderDefinition(std::string_view name)
    {
        const auto& all = ShaderCatalogue();
        const auto found = std::find_if(all.begin(), all.end(), [name](const auto& item) { return item.name == name; });
        return found == all.end() ? nullptr : &*found;
    }

    inline bool IsShaderVariableValid(std::string_view shader, std::string_view variable)
    {
        const auto* definition = FindShaderDefinition(shader);
        if (!definition) return false;
        return std::any_of(definition->variables.begin(), definition->variables.end(),
            [variable](const auto& item) { return item.name == variable; });
    }

    inline ShaderEffect CreateDefaultShaderEffect(std::string shader, Beats start, Beats end)
    {
        const auto* definition = FindShaderDefinition(shader);
        if (!definition) throw std::invalid_argument("Unknown RPE shader name.");
        ShaderEffect effect;
        effect.shader = std::move(shader);
        effect.start = NormalizeBeats(start);
        effect.end = NormalizeBeats(end);
        for (const auto& variable : definition->variables)
            effect.vars.emplace_back(std::string(variable.name), variable.value);
        return effect;
    }
}
