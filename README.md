# Ez:PhiEdit

一个使用 C++/WinRT 构建的 UWP Phi 自制谱编辑器（制谱器）。

项目以 PhiEdit-2573 为主要参考，上游 RPE 数据模型及纯算法正逐步迁移为标准 C++ Core，UWP/WinUI 负责应用层与平台适配。

## 技术方向

- UWP、C++/WinRT、WinUI 2 for UWP、XAML
- Core 优先使用标准 C++，避免依赖 XAML / WinRT UI 类型
- RPE 拍数保留三元组表示，按 BPM 分段计算秒数
- 编辑器 UI、渲染、音频和系统集成采用 UWP 原生实现

## 已尝试迁移的模块

- [x] RPE 拍数、BPM、拍数运算与秒数换算
- [x] RPE META、Note、Event、EventLayer、JudgeLine、BlockArea、Effect/Extra 基础数据结构
- [x] 缓动枚举、缓动函数与贝塞尔曲线
- [x] 数值、颜色、文本事件插值的基础实现
- [x] 官方谱面基础数据结构（Note、JudgeLine、BPM、BlockArea）
- [x] 数学、颜色、排序、验证工具
- [x] 表达式计算器
- [x] 历史记录栈、事件分发器、选择集基础设施
- [x] 噪域矩形变换、点包含和多边形相交基础几何
- [x] 核心冒烟测试与 GitHub Actions 工作流配置

## 尚未完成 / 不能直接移植的部分

- 完整 RPE / 官方格式 JSON 解析、错误恢复、校验和序列化
- 上游全部模型类的逐字段、逐默认值、逐行为核对；当前结构仍是迁移中的版本
- 完整事件排序维护、禁用事件查找、速度事件累计位移缓存、所有事件类型求值
- 噪域完整几何布尔运算、裁剪/合并及全部事件驱动中心轨迹
- 完整谱面格式转换、导入导出、资源包加载
- 完整撤销重做命令、剪贴板、多选和批量编辑操作
- Canvas/WebGL 渲染器、鼠标交互、判定模拟、自动游玩
- HTML Audio / WebAudio、图片与纹理资源、FFmpeg 视频渲染
- Vue / Element Plus / Electron 页面与主进程；这些属于平台相关实现，需改写为 UWP/WinUI、Direct2D/Direct3D、Media Foundation 等
- Visual Studio UWP Debug/Release 构建验证

## 构建与测试

纯 C++ Core 冒烟测试入口：`tests/CoreSmoke.cpp`。
GitHub Actions 工作流：`.github/workflows/core-smoke.yml`。

当前尚未获得 GitHub Actions 的实际运行结果，也未在 Visual Studio 中完成 UWP 编译验证。不能据此认定工程已经通过构建。

## 上游来源与许可

RPE 模型与可移植算法迁移自 [PhiEdit-2573](https://github.com/Chengxuxiaoyuan-2573/Phiedit-2573)，作者程序小袁_2573，遵循 MIT License。详见 [LICENSE](LICENSE) 和 [Core/THIRD_PARTY_PORTING.md](Core/THIRD_PARTY_PORTING.md)。


## UWP 平台迁移进度

- 已将 Electron 文件对话框与 Node.js 文件读写迁移为 UWP `FileOpenPicker`、`FileSavePicker` 和 `Windows.Storage.FileIO`。
- 已接入 UWP `MediaPlayer` / `MediaPlayerElement`，支持选择本地音频并独立试听。
- 当前可选择并解析 RPE JSON，检查核心顶层字段，显示谱面元数据与 BPM / 判定线 / 噪域数量，并将原始 JSON 保存到用户选择的位置。
- 当前采用保留未知字段的 UWP JSON 文档适配器，并提供基础字段恢复、音符/事件/判定线编辑和 JSON 序列化；尚不等价于上游完整模型层。
- 当前音频试听尚未与谱面偏移、时间轴和自动播放同步。
- UWP 文件选择器、MediaPlayer 与页面交互尚未经过 Visual Studio 实机编译验证。


## UWP 编辑器功能迁移（第一轮）

- RPE JSON 文档适配器：检查根结构、读取 BPM 分段、统计对象，并在原始 JSON 上修改音符，未识别字段保留。
- 资源文件夹导入：使用 UWP FolderPicker 递归复制文件夹及子目录；ZIP 容器仍未实现。
- 编辑交互：画布点击创建 Tap、点击音符选中、删除音符、撤销和重做。
- 画布渲染：XAML Canvas 绘制 16 拍视窗网格、判定线、音符和播放位置指示线；这是首轮编辑器预览渲染，不等价于上游完整 RPE 渲染器。
- 播放与模拟：MediaPlayer 播放、播放头跟随、时间轴拖动定位，以及基于 RPE BPM 时间换算的最近音符简化判定测试。
- 当前仍缺：完整规范级 RPE 解析/校验、ZIP 谱包、纹理解码与纹理引用、精确事件曲线/Bezier、完整判定线父子变换、Direct3D Shader、完整判定状态机与手势模拟。
- 上述 UWP 页面代码尚未进行 Visual Studio 编译验证。


## 第二轮编辑器补全

- 音符属性面板：Tap / Hold / Flick / Drag，位置、大小、透明度、速度、开始/结束拍数编辑。
- 音符内部剪贴板：复制与按 1/4 拍偏移粘贴。
- 判定线：新增、删除，并在删除时修正其他判定线的 father 索引。
- 事件：新增基础事件层的 moveX / moveY / rotate / alpha / speed，以及 extended 的 scaleX / scaleY / color / text 示例事件；渲染预览支持数值缓动和 Bezier。
- BPM：在当前播放拍位置添加 BPM 节点并排序。
- 噪域：创建带时间范围和矩形边界的基础噪域对象。
- 校验：新增基础 RPE 结构检查；不是完整官方格式验证器。
- 渲染：按事件值绘制判定线位移/旋转预览、Hold 时长、不同音符类型、扩展事件标记和噪域矩形。
- 资源导入：支持目录递归复制，保留子目录结构。
- 撤销/重做：按完整 JSON 快照记录编辑后的状态。
- 仍待完善：凹多边形完整布尔运算、Direct3D Shader、纹理解码与判定线贴图、Drag/Flick 手势判定、Hold 连续保持判定、事件曲线可视化编辑和批量事件编辑。ZIP 解包与文件夹递归导入已有初版实现。


## 第三轮：模型恢复与判定模拟

- RPE 文档加载增加默认值恢复：META、BPMList、judgeLineGroup、blockAreaList、judgeLineList、判定线基础字段与四层事件数组。
- 新增标准 C++ 判定引擎，按上游 Tap/Hold/Drag/Flick 判定窗口区分 PERFECT / GOOD / BAD / MISS。
- 增加自动游玩开关，播放时推进判定并统计成绩。
- 手动判定按钮现在通过判定引擎选择有效时间窗口内最近的未判定音符。


## 第三轮补充说明

RPE 加载现在会对缺失的常见顶层字段、META 字段、判定线属性、音符属性及事件层数组执行默认值恢复。判定引擎已加入播放驱动的自动游玩和分类型判定窗口。该恢复器并非官方 RPE 全量 schema 校验器，遇到结构异常或未知扩展字段仍应以原始 JSON 备份为准。

- 判定模拟在每次谱面编辑后重建音符时间表，避免编辑后仍使用旧判定数据。


## Native C++ source-port pass

- Added a schema normalization layer based on PhiEdit-2573 RPE chart, META, note, event, event-layer, judge-line and block-area models. Unknown JSON properties remain intact; known fields, defaults, event tracks, BPM ordering and note ordering are normalized.
- Added parent judge-line transform and multi-selection / relative clipboard core services based on the upstream renderer managers.
- Updated the judgement core to use upstream Tap/Hold/Drag/Flick timing windows, hold completion timing, rewind recovery, combo and score calculation.
- Added ZIP archive extraction through vendored miniz 3.x (Unlicense/public domain), with traversal protection, entry-count limit and per-file extraction limit.

These are core migration modules. Their existence does not imply the XAML renderer, pointer gesture pipeline, texture/shader system or all gameplay effects are fully integrated yet.

- CI 增加 miniz ZIP 写入/读取往返测试，验证压缩库本身可用，而不只检查 UWP 包装层接口。

- 噪域任意多边形并集、交集、差集与异或运算现通过 Clipper2 C++ 引擎提供，坐标以 1e-6 精度量化；原有快速凸多边形相交工具仍保留用于简单检测。
