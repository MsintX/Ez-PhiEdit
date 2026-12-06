#pragma once
// Typed parser/serializer for PhiEdit RPE extra.json (BPM and shader effects).
#include "RpeModel.h"
#include "ShaderCatalog.h"
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Data.Json.h>
#include <algorithm>
#include <array>
#include <string>
#include <variant>
#include <vector>

namespace Ez::PhiEdit::Uwp
{
    class ExtraDocument final
    {
        using JsonObject=winrt::Windows::Data::Json::JsonObject;
        using JsonArray=winrt::Windows::Data::Json::JsonArray;
        using JsonValue=winrt::Windows::Data::Json::JsonValue;
        using IJsonValue=winrt::Windows::Data::Json::IJsonValue;
        using ValueType=winrt::Windows::Data::Json::JsonValueType;

        static double Number(JsonObject const&o,winrt::hstring const&key,double fallback=0.0)
        {
            if(!o.HasKey(key))return fallback;
            auto v=o.GetNamedValue(key);
            return v.ValueType()==ValueType::Number?v.GetNumber():fallback;
        }
        static bool Boolean(JsonObject const&o,winrt::hstring const&key,bool fallback=false)
        {
            if(!o.HasKey(key))return fallback;
            auto v=o.GetNamedValue(key);
            return v.ValueType()==ValueType::Boolean?v.GetBoolean():fallback;
        }
        static std::string String(JsonObject const&o,winrt::hstring const&key,std::string fallback={})
        {
            if(!o.HasKey(key))return fallback;
            auto v=o.GetNamedValue(key);
            return v.ValueType()==ValueType::String?winrt::to_string(v.GetString()):fallback;
        }
        static Core::Beats ReadBeats(JsonObject const&o,winrt::hstring const&key)
        {
            if(!o.HasKey(key))return Core::ZeroBeats;
            auto v=o.GetNamedValue(key);
            if(v.ValueType()!=ValueType::Array)return Core::ZeroBeats;
            auto a=v.GetArray();if(a.Size()!=3)return Core::ZeroBeats;
            return Core::NormalizeBeats({
                static_cast<std::int64_t>(a.GetAt(0).GetNumber()),
                static_cast<std::int64_t>(a.GetAt(1).GetNumber()),
                static_cast<std::int64_t>(a.GetAt(2).GetNumber())});
        }
        static JsonArray BeatsJson(Core::Beats const&input)
        {
            auto b=Core::NormalizeBeats(input);JsonArray a;
            a.Append(JsonValue::CreateNumberValue(static_cast<double>(b.integer)));
            a.Append(JsonValue::CreateNumberValue(static_cast<double>(b.numerator)));
            a.Append(JsonValue::CreateNumberValue(static_cast<double>(b.denominator)));
            return a;
        }
        static std::vector<Core::BPM> ReadBpmList(JsonArray const&array,std::vector<winrt::hstring>&warnings)
        {
            std::vector<Core::BPM> result;
            for(std::uint32_t i=0;i<array.Size();++i){
                auto value=array.GetAt(i);if(value.ValueType()!=ValueType::Object){warnings.push_back(L"extra.json BPM 节点不是对象，已跳过。");continue;}
                auto object=value.GetObject();Core::BPM bpm;
                bpm.bpm=Number(object,L"bpm",120.0);bpm.startTime=ReadBeats(object,L"startTime");
                if(!std::isfinite(bpm.bpm)||bpm.bpm<=0){warnings.push_back(L"extra.json 含无效 BPM，已跳过。");continue;}
                result.push_back(bpm);
            }
            return Core::NormalizeBpmList(std::move(result));
        }
        static Core::ShaderVector ReadShaderVector(IJsonValue const&value,bool&valid)
        {
            valid=true;
            if(value.ValueType()==ValueType::Number)return value.GetNumber();
            if(value.ValueType()!=ValueType::Array){valid=false;return 0.0;}
            auto array=value.GetArray();
            if(array.Size()==2){std::array<double,2> v{};for(std::uint32_t i=0;i<2;++i)v[i]=array.GetAt(i).GetNumber();return v;}
            if(array.Size()==3){std::array<double,3> v{};for(std::uint32_t i=0;i<3;++i)v[i]=array.GetAt(i).GetNumber();return v;}
            if(array.Size()==4){std::array<double,4> v{};for(std::uint32_t i=0;i<4;++i)v[i]=array.GetAt(i).GetNumber();return v;}
            valid=false;return 0.0;
        }
        static IJsonValue ShaderValue(Core::ShaderVector const&value)
        {
            if(auto p=std::get_if<double>(&value))return JsonValue::CreateNumberValue(*p);
            JsonArray array;
            if(auto p=std::get_if<std::array<double,2>>(&value))for(auto v:*p)array.Append(JsonValue::CreateNumberValue(v));
            else if(auto p=std::get_if<std::array<double,3>>(&value))for(auto v:*p)array.Append(JsonValue::CreateNumberValue(v));
            else if(auto p=std::get_if<std::array<double,4>>(&value))for(auto v:*p)array.Append(JsonValue::CreateNumberValue(v));
            return array;
        }

    public:
        static Core::Extra Parse(JsonObject const&source,JsonObject const&chart,std::vector<winrt::hstring>&warnings)
        {
            Core::Extra result;
            if(source.HasKey(L"bpm")&&source.GetNamedValue(L"bpm").ValueType()==ValueType::Array)
                result.bpm=ReadBpmList(source.GetNamedArray(L"bpm"),warnings);
            if(result.bpm.empty()&&chart.HasKey(L"BPMList")&&chart.GetNamedValue(L"BPMList").ValueType()==ValueType::Array)
                result.bpm=ReadBpmList(chart.GetNamedArray(L"BPMList"),warnings);
            if(source.HasKey(L"effects")&&source.GetNamedValue(L"effects").ValueType()==ValueType::Array){
                auto effects=source.GetNamedArray(L"effects");
                for(std::uint32_t i=0;i<effects.Size();++i){
                    auto value=effects.GetAt(i);if(value.ValueType()!=ValueType::Object){warnings.push_back(L"extra.json 特效节点不是对象，已跳过。");continue;}
                    auto object=value.GetObject();Core::ShaderEffect effect;
                    effect.start=ReadBeats(object,L"start");effect.end=ReadBeats(object,L"end");
                    effect.shader=String(object,L"shader","chromatic");effect.description=String(object,L"description");
                    effect.global=Boolean(object,L"global");effect.isDisabled=Boolean(object,L"isDisabled");
                    if(object.HasKey(L"vars")&&object.GetNamedValue(L"vars").ValueType()==ValueType::Object){
                        auto vars=object.GetNamedObject(L"vars");
                        for(auto const&entry:vars){
                            bool valid=false;auto variable=ReadShaderVector(entry.Value(),valid);
                            if(!valid){warnings.push_back(L"特效参数格式无效，已忽略："+entry.Key());continue;}
                            auto name=winrt::to_string(entry.Key());
                            if(!Core::IsShaderVariableValid(effect.shader,name))warnings.push_back(L"未知着色器参数已保留："+entry.Key());
                            effect.vars.emplace_back(std::move(name),std::move(variable));
                        }
                    }
                    effect.cachedStartSeconds=Core::BeatsToSeconds(result.bpm,effect.start);
                    effect.cachedEndSeconds=Core::BeatsToSeconds(result.bpm,effect.end);
                    result.effects.push_back(std::move(effect));
                }
            }
            return result;
        }

        static JsonObject Serialize(Core::Extra const&extra)
        {
            JsonObject root;JsonArray bpm;
            for(auto const&item:extra.bpm){JsonObject object;object.Insert(L"bpm",JsonValue::CreateNumberValue(item.bpm));object.Insert(L"startTime",BeatsJson(item.startTime));bpm.Append(object);}
            root.Insert(L"bpm",bpm);
            JsonArray effects;
            for(auto const&item:extra.effects){
                JsonObject object;object.Insert(L"start",BeatsJson(item.start));object.Insert(L"end",BeatsJson(item.end));
                object.Insert(L"shader",JsonValue::CreateStringValue(winrt::to_hstring(item.shader)));
                object.Insert(L"description",JsonValue::CreateStringValue(winrt::to_hstring(item.description)));
                object.Insert(L"global",JsonValue::CreateBooleanValue(item.global));
                object.Insert(L"isDisabled",JsonValue::CreateBooleanValue(item.isDisabled));
                JsonObject vars;for(auto const&variable:item.vars)vars.Insert(winrt::to_hstring(variable.first),ShaderValue(variable.second));
                object.Insert(L"vars",vars);effects.Append(object);
            }
            root.Insert(L"effects",effects);return root;
        }
    };
}
