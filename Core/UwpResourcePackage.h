#pragma once

#include <winrt/Windows.Storage.h>
#include <winrt/Windows.Storage.Pickers.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Storage.FileProperties.h>
#include <algorithm>
#include <functional>
#include <string>
#include <vector>

namespace Ez::PhiEdit::Uwp
{
    struct ResourcePackage final
    {
        Windows::Storage::StorageFolder chartFolder{ nullptr };
        Windows::Storage::StorageFolder assetsFolder{ nullptr };
        std::vector<Windows::Storage::StorageFile> importedFiles;

        winrt::fire_and_forget ImportFolderAsync(
            Windows::Foundation::IInspectable const& owner,
            std::function<void(Windows::Storage::StorageFolder const&, std::uint32_t)> completed)
        {
            Windows::Storage::Pickers::FolderPicker picker;
            picker.SuggestedStartLocation(Windows::Storage::Pickers::PickerLocationId::DocumentsLibrary);
            picker.FileTypeFilter().Append(L"*");
            auto source = co_await picker.PickSingleFolderAsync();
            if (!source) co_return;

            auto local = Windows::Storage::ApplicationData::Current().LocalFolder();
            assetsFolder = co_await local.CreateFolderAsync(
                L"PhiEditResources", Windows::Storage::CreationCollisionOption::OpenIfExists);
            importedFiles.clear();
            auto files = co_await source.GetFilesAsync();
            for (auto const& file : files)
            {
                auto copy = co_await file.CopyAsync(
                    assetsFolder, file.Name(),
                    Windows::Storage::NameCollisionOption::ReplaceExisting);
                importedFiles.push_back(copy);
            }
            chartFolder = source;
            completed(source, static_cast<std::uint32_t>(importedFiles.size()));
        }
    };
}
