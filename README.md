# Ez:PhiEdit

一个使用 C++/WinRT 构建的 UWP Phi 自制谱编辑器（制谱器）。

> 当前状态：项目初始化阶段。此仓库目前包含 UWP 应用骨架与独立于 UI 的基础谱面时间类型，尚不具备实际制谱功能。

## 技术方向

- UWP
- C++/WinRT
- WinUI 2 for UWP + XAML
- C++ 谱面核心
- RPE 谱面格式兼容目标

## 项目结构

```text
Ez-PhiEdit/
├─ Ez-PhiEdit.sln
├─ src/
│  └─ Ez.PhiEdit.App/
│     ├─ Assets/
│     ├─ Core/
│     │  └─ Beats.h
│     ├─ App.xaml
│     ├─ App.xaml.h / App.xaml.cpp
│     ├─ MainPage.xaml
│     ├─ MainPage.xaml.h / MainPage.xaml.cpp
│     ├─ main.cpp
│     ├─ Package.appxmanifest
│     └─ Ez.PhiEdit.App.vcxproj
└─ .gitignore
```

## 开发环境

- Visual Studio 2022
- 使用 C++ 的通用 Windows 平台开发工作负载
- Windows 10 SDK 10.0.19041.0
- NuGet 包还原可用

打开根目录下的 `Ez-PhiEdit.sln`，选择 x64 配置并还原 NuGet 包。

## 设计目标

Ez:PhiEdit 以 PhiEdit-2573 的成熟制谱功能与交互为参考，兼容 RPE 谱面体系，并使用原生 UWP / C++/WinRT / WinUI 2 重建界面与底层结构。

谱面核心应尽量保持为标准 C++，避免依赖 XAML、Dispatcher 或其他 UI 类型。
