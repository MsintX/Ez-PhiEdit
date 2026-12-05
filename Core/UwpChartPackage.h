#pragma once
// RPE package resource indexing and metadata resolution for UWP.
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Data.Json.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Storage.h>
#include <winrt/Windows.Storage.Streams.h>
#include <algorithm>
#include <cwctype>
#include <string>
#include <string_view>
#include <initializer_list>
#include <vector>

namespace Ez::PhiEdit::Uwp
{
    struct IndexedResource final
    {
        winrt::hstring relativePath;
        winrt::Windows::Storage::StorageFile file{nullptr};
    };

    struct ChartPackage final
    {
        winrt::Windows::Storage::StorageFolder root{nullptr};
        winrt::Windows::Storage::StorageFile chartFile{nullptr};
        winrt::Windows::Storage::StorageFile extraFile{nullptr};
        winrt::Windows::Storage::StorageFile musicFile{nullptr};
        winrt::Windows::Storage::StorageFile backgroundFile{nullptr};
        winrt::Windows::Data::Json::JsonObject chart{nullptr};
        winrt::Windows::Data::Json::JsonObject extra{nullptr};
        std::vector<IndexedResource> resources;
        std::vector<IndexedResource> textures;
        std::vector<winrt::hstring> warnings;

        static std::wstring Lower(std::wstring value)
        {
            std::transform(value.begin(),value.end(),value.begin(),[](wchar_t c){return static_cast<wchar_t>(std::towlower(c));});
            return value;
        }
        static std::wstring Normalize(std::wstring value)
        {
            for(auto&c:value)if(c==L'\\')c=L'/';
            while(value.rfind(L"./",0)==0)value.erase(0,2);
            while(!value.empty()&&value.front()==L'/')value.erase(value.begin());
            return Lower(std::move(value));
        }
        static std::wstring Extension(std::wstring const&name)
        {
            auto pos=name.find_last_of(L'.');
            return pos==std::wstring::npos?std::wstring{}:Lower(name.substr(pos));
        }
        static winrt::Windows::Foundation::IAsyncAction IndexFolderAsync(
            winrt::Windows::Storage::StorageFolder folder,std::wstring prefix,
            std::vector<IndexedResource>& output)
        {
            auto files=co_await folder.GetFilesAsync();
            for(auto const&file:files)
                output.push_back({winrt::hstring(prefix+file.Name().c_str()),file});
            auto folders=co_await folder.GetFoldersAsync();
            for(auto const&child:folders)
                co_await IndexFolderAsync(child,prefix+child.Name().c_str()+L"/",output);
        }
        static winrt::Windows::Storage::StorageFile FindExactOrUniqueName(
            std::vector<IndexedResource> const&items,winrt::hstring const&path)
        {
            if(path.empty())return nullptr;
            const auto wanted=Normalize(path.c_str());
            for(auto const&item:items)if(Normalize(item.relativePath.c_str())==wanted)return item.file;
            const auto slash=wanted.find_last_of(L'/');
            const auto base=slash==std::wstring::npos?wanted:wanted.substr(slash+1);
            winrt::Windows::Storage::StorageFile match{nullptr};
            for(auto const&item:items){
                if(Lower(item.file.Name().c_str())!=base)continue;
                if(match)return nullptr; // Ambiguous basename: never guess between resources.
                match=item.file;
            }
            return match;
        }
        static winrt::Windows::Storage::StorageFile FindFirstExtension(
            std::vector<IndexedResource> const&items,std::initializer_list<std::wstring_view> extensions)
        {
            for(auto const&item:items){
                auto ext=Extension(item.file.Name().c_str());
                for(auto candidate:extensions)if(ext==candidate)return item.file;
            }
            return nullptr;
        }
        static winrt::hstring ReadMetaPath(
            winrt::Windows::Data::Json::JsonObject const&chart,wchar_t const*key)
        {
            using namespace winrt::Windows::Data::Json;
            if(!chart||!chart.HasKey(L"META"))return {};
            auto value=chart.GetNamedValue(L"META");
            if(value.ValueType()!=JsonValueType::Object)return {};
            auto meta=value.GetObject();
            if(!meta.HasKey(key))return {};
            auto field=meta.GetNamedValue(key);
            return field.ValueType()==JsonValueType::String?field.GetString():winrt::hstring{};
        }
        static winrt::Windows::Foundation::IAsyncAction LoadAsync(
            winrt::Windows::Storage::StorageFolder const&folder,ChartPackage&output)
        {
            using namespace winrt::Windows::Data::Json;
            using namespace winrt::Windows::Storage;
            output=ChartPackage{};
            output.root=folder;
            co_await IndexFolderAsync(folder,L"",output.resources);

            for(auto const&item:output.resources){
                const auto ext=Extension(item.file.Name().c_str());
                if(ext!=L".json"&&ext!=L".rpe")continue;
                if(Lower(item.file.Name().c_str())==L"extra.json"){output.extraFile=item.file;continue;}
                try{
                    auto text=co_await FileIO::ReadTextAsync(item.file);
                    auto json=JsonObject::Parse(text);
                    if(json.HasKey(L"BPMList")&&json.HasKey(L"judgeLineList")){
                        output.chartFile=item.file;output.chart=json;break;
                    }
                }catch(...){}
            }
            if(!output.chartFile)throw winrt::hresult_invalid_argument(L"谱包中没有找到有效的 RPE JSON（需要 BPMList 和 judgeLineList）。");

            if(output.extraFile){
                try{output.extra=JsonObject::Parse(co_await FileIO::ReadTextAsync(output.extraFile));}
                catch(...){output.warnings.push_back(L"extra.json 无法解析，已保留原文件但不加载其数据。");}
            }
            output.musicFile=FindExactOrUniqueName(output.resources,ReadMetaPath(output.chart,L"song"));
            output.backgroundFile=FindExactOrUniqueName(output.resources,ReadMetaPath(output.chart,L"background"));
            if(!output.musicFile)output.musicFile=FindFirstExtension(output.resources,{L".ogg",L".mp3",L".wav",L".m4a",L".aac",L".flac"});
            if(!output.backgroundFile)output.backgroundFile=FindFirstExtension(output.resources,{L".png",L".jpg",L".jpeg",L".bmp",L".webp"});
            if(!output.musicFile)output.warnings.push_back(L"谱包中没有找到音乐文件。");
            if(!output.backgroundFile)output.warnings.push_back(L"谱包中没有找到背景图片。");

            for(auto const&item:output.resources){
                const auto ext=Extension(item.file.Name().c_str());
                if(ext!=L".png"&&ext!=L".jpg"&&ext!=L".jpeg"&&ext!=L".bmp"&&ext!=L".webp")continue;
                if(output.backgroundFile&&item.file.Path()==output.backgroundFile.Path())continue;
                output.textures.push_back(item);
            }
        }
    };
}
