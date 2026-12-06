#pragma once

#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Storage.h>
#include <winrt/Windows.Storage.Pickers.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Storage.FileProperties.h>
#include <algorithm>
#include <functional>
#include <string>
#include <vector>
#include <winrt/Windows.Foundation.h>

namespace Ez::PhiEdit::Uwp
{
    namespace Windows = winrt::Windows;
    using Windows::Foundation::IAsyncAction;
    using winrt::fire_and_forget;
    using Windows::Foundation::IInspectable;
    struct ResourcePackage final
    {
        static Windows::Foundation::IAsyncAction CopyFolderRecursiveAsync(
            Windows::Storage::StorageFolder const& source,
            Windows::Storage::StorageFolder const& destination)
        {
            auto files = co_await source.GetFilesAsync();
            for (auto const& file : files)
                co_await file.CopyAsync(destination, file.Name(), Windows::Storage::NameCollisionOption::ReplaceExisting);
            auto folders = co_await source.GetFoldersAsync();
            for (auto const& folder : folders)
            {
                auto child = co_await destination.CreateFolderAsync(folder.Name(), Windows::Storage::CreationCollisionOption::OpenIfExists);
                co_await CopyFolderRecursiveAsync(folder, child);
            }
        }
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
            co_await CopyFolderRecursiveAsync(source, assetsFolder);
            auto files = co_await assetsFolder.GetFilesAsync();
            for (auto const& file : files) importedFiles.push_back(file);
            chartFolder = source;
            completed(source, static_cast<std::uint32_t>(importedFiles.size()));
        }
    };
}
