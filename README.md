# Ez:PhiEdit

一个使用 C++/WinRT 构建的 UWP Phi 自制谱编辑器（制谱器）。

当前工程处于核心模型迁移阶段。目标是以 PhiEdit-2573 的 RPE 数据结构和行为为基准，迁移到标准 C++ 核心与 UWP/WinUI 前端。

## 技术方向

- UWP、C++/WinRT、WinUI 2 for UWP、XAML
- Core 使用标准 C++，与 XAML / WinRT UI 解耦
- RPE 拍数仍使用三元组表示，不在模型层统一换算为秒
- 编辑器布局与交互参考 PhiEdit-2573，具体桌面 UI 和渲染逐步迁移

## 当前状态

- [x] RPE 拍数结构与 BPM 分段换算基础
- [x] 核心模型结构：META、Note、Event、EventLayer、JudgeLine、BlockArea、Extra
- [x] 缓动枚举与事件数据字段的上游数值对齐
- [ ] 完整 RPE JSON 解析、校验与序列化
- [ ] 噪域几何布尔运算与全部噪域事件求值
- [ ] 事件插值、速度累计位移、撤销重做
- [ ] 音频、编辑画布、Shader 与视频导出
- [ ] Visual Studio UWP Debug/Release 实机编译验证

> 本次核心结构迁移不代表 RPE 文件读写和完整编辑器功能已经完成。请勿将未实现的 JSON I/O、渲染或编辑行为视为可用。

## 上游来源与许可

RPE 模型迁移自 [PhiEdit-2573](https://github.com/Chengxuxiaoyuan-2573/Phiedit-2573)，作者程序小袁_2573，遵循 MIT License。详见 [LICENSE](LICENSE) 与 [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)。
