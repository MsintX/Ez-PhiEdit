#pragma once
#include "../ThirdParty/miniz/miniz.h"
#include "../ThirdParty/miniz/miniz_zip.h"
#include <winrt/Windows.Storage.h>
#include <winrt/Windows.Storage.Streams.h>
#include <winrt/Windows.Data.Json.h>
#include <algorithm>
#include <cstdint>
#include <cwctype>
#include <string>
#include <utility>
#include <vector>
namespace Ez::PhiEdit::Uwp{
struct ZipPackage final{
 static bool SafeEntryPath(std::string const&raw,std::vector<std::string>&parts){
  parts.clear();if(raw.empty()||raw[0]=='/'||raw[0]=='\\')return false;std::string part;
  for(char ch:raw){if(ch=='/'||ch=='\\'){if(part==".."||part.find(':')!=std::string::npos)return false;if(!part.empty()&&part!=".")parts.push_back(part);part.clear();}else part.push_back(ch);}
  if(part==".."||part.find(':')!=std::string::npos)return false;if(!part.empty()&&part!=".")parts.push_back(part);return !parts.empty();
 }
 static winrt::Windows::Foundation::IAsyncAction ExtractAsync(winrt::Windows::Storage::StorageFile const&archive,winrt::Windows::Storage::StorageFolder const&destination){
  using namespace winrt::Windows::Storage;using namespace winrt::Windows::Storage::Streams;
  auto buffer=co_await FileIO::ReadBufferAsync(archive);std::vector<std::uint8_t> bytes(buffer.Length());auto reader=DataReader::FromBuffer(buffer);reader.ReadBytes(winrt::array_view<std::uint8_t>(bytes));
  mz_zip_archive zip{};if(!mz_zip_reader_init_mem(&zip,bytes.data(),bytes.size(),0))throw winrt::hresult_invalid_argument(L"ZIP 文件目录无效或压缩格式不受支持。");
  struct ZipGuard{mz_zip_archive*p;~ZipGuard(){mz_zip_reader_end(p);}}guard{&zip};
  auto count=mz_zip_reader_get_num_files(&zip);if(count>20000)throw winrt::hresult_invalid_argument(L"ZIP 文件数量超过 20000 项的安全限制。");
  std::uint64_t totalUncompressed=0;
  for(mz_uint i=0;i<count;++i){mz_zip_archive_file_stat st{};if(!mz_zip_reader_file_stat(&zip,i,&st))continue;std::vector<std::string> parts;if(!SafeEntryPath(st.m_filename,parts))continue;
   if(st.m_uncomp_size>256ull*1024*1024)throw winrt::hresult_invalid_argument(L"ZIP 单个文件超过 256 MiB 的安全限制。");
   if(st.m_uncomp_size>1024ull*1024*1024-totalUncompressed)throw winrt::hresult_invalid_argument(L"ZIP 解压总量超过 1 GiB 的安全限制。");
   totalUncompressed+=st.m_uncomp_size;
   StorageFolder folder=destination;for(std::size_t p=0;p+1<parts.size();++p)folder=co_await folder.CreateFolderAsync(winrt::to_hstring(parts[p]),CreationCollisionOption::OpenIfExists);
   if(st.m_is_directory){co_await folder.CreateFolderAsync(winrt::to_hstring(parts.back()),CreationCollisionOption::OpenIfExists);continue;}
   std::vector<std::uint8_t> output(static_cast<std::size_t>(st.m_uncomp_size));
   if(st.m_uncomp_size&&!mz_zip_reader_extract_to_mem(&zip,i,output.data(),output.size(),0))throw winrt::hresult_invalid_argument(L"ZIP 条目解压失败。");
   auto file=co_await folder.CreateFileAsync(winrt::to_hstring(parts.back()),CreationCollisionOption::ReplaceExisting);
   co_await FileIO::WriteBytesAsync(file,winrt::array_view<std::uint8_t const>(output));
  }
 }
 static winrt::Windows::Foundation::IAsyncOperation<winrt::Windows::Storage::StorageFile> FindChartAsync(winrt::Windows::Storage::StorageFolder const&folder){
  auto files=co_await folder.GetFilesAsync();for(auto const&file:files){std::wstring name(file.Name().c_str());std::transform(name.begin(),name.end(),name.begin(),[](wchar_t c){return static_cast<wchar_t>(std::towlower(c));});
   if(name.size()<5||name.substr(name.size()-5)!=L".json"||name==L"extra.json")continue;
   try{auto content=co_await winrt::Windows::Storage::FileIO::ReadTextAsync(file);auto root=winrt::Windows::Data::Json::JsonObject::Parse(content);if(root.HasKey(L"BPMList")&&root.HasKey(L"judgeLineList"))co_return file;}catch(...){}}
  auto folders=co_await folder.GetFoldersAsync();for(auto const&child:folders){auto found=co_await FindChartAsync(child);if(found)co_return found;}co_return nullptr;
 }

 static winrt::Windows::Foundation::IAsyncAction AddFolderToArchiveAsync(
  winrt::Windows::Storage::StorageFolder folder,std::string prefix,
  mz_zip_archive* archive,std::uint64_t* totalBytes){
  using namespace winrt::Windows::Storage;using namespace winrt::Windows::Storage::Streams;
  auto files=co_await folder.GetFilesAsync();
  for(auto const&file:files){
   auto name=prefix+winrt::to_string(file.Name());
   if(name.empty()||name.size()>4096)throw winrt::hresult_invalid_argument(L"ZIP 条目路径无效或过长。");
   auto buffer=co_await FileIO::ReadBufferAsync(file);
   if(buffer.Length()>1024ull*1024*1024-*totalBytes)throw winrt::hresult_invalid_argument(L"待导出资源总量超过 1 GiB。");
   *totalBytes+=buffer.Length();
   std::vector<std::uint8_t> bytes(buffer.Length());
   auto reader=DataReader::FromBuffer(buffer);
   if(!bytes.empty())reader.ReadBytes(winrt::array_view<std::uint8_t>(bytes));
   if(!mz_zip_writer_add_mem(archive,name.c_str(),bytes.empty()?nullptr:bytes.data(),bytes.size(),static_cast<mz_uint>(MZ_DEFAULT_COMPRESSION)))
    throw winrt::hresult_invalid_argument(L"ZIP 文件写入失败。");
  }
  auto folders=co_await folder.GetFoldersAsync();
  for(auto const&child:folders){
   auto childPrefix=prefix+winrt::to_string(child.Name())+"/";
   co_await AddFolderToArchiveAsync(child,std::move(childPrefix),archive,totalBytes);
  }
 }
 static winrt::Windows::Foundation::IAsyncAction CreateAsync(
  winrt::Windows::Storage::StorageFolder const&source,
  winrt::Windows::Storage::StorageFile const&destination){
  mz_zip_archive zip{};
  if(!mz_zip_writer_init_heap(&zip,0,0))throw winrt::hresult_invalid_argument(L"无法初始化 ZIP 写入器。");
  struct WriterGuard{mz_zip_archive*zip;~WriterGuard(){mz_zip_writer_end(zip);}}guard{&zip};
  std::uint64_t total=0;
  co_await AddFolderToArchiveAsync(source,{},&zip,&total);
  void* archiveData=nullptr;size_t archiveSize=0;
  if(!mz_zip_writer_finalize_heap_archive(&zip,&archiveData,&archiveSize))
   throw winrt::hresult_invalid_argument(L"ZIP 归档收尾失败。");
  struct BufferGuard{void*p;~BufferGuard(){if(p)mz_free(p);}}bufferGuard{archiveData};
  if(archiveSize>static_cast<size_t>(1024ull*1024*1024))throw winrt::hresult_invalid_argument(L"生成的 ZIP 超过 1 GiB 安全限制。");
  auto begin=static_cast<std::uint8_t const*>(archiveData);
  co_await winrt::Windows::Storage::FileIO::WriteBytesAsync(destination,
   winrt::array_view<std::uint8_t const>(begin,begin+archiveSize));
 }
};
}