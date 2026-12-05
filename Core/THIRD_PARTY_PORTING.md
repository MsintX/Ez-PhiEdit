# PhiEdit-2573 portable-code migration

The Core port is derived from PhiEdit-2573 (Copyright © 2025 程序小袁_2573), licensed under MIT; see repository-root LICENSE.

This migration targets portable data and algorithm layers. Browser/UI/runtime-specific modules (Vue components, Electron preload/main process, DOM/Canvas/WebGL rendering, WebAudio, OffscreenCanvas, HTMLImageElement, FFmpeg process orchestration, file dialogs, OS integration and Windows-specific interaction) are intentionally not copied as if they were portable. They require UWP/WinUI, Direct2D/Direct3D, Media Foundation/WinRT, or another platform adapter.

The files in this directory are a C++ port/reimplementation, not a byte-for-byte or behavior-complete translation. In particular, the polygon boolean/offset geometry engine, full event interpolation and event sorting/caching, complete RPE/official JSON validation and serialization, package loading, chart conversion, rendering, autoplay, video export and the editor's complete history/clipboard commands remain outstanding. Do not treat these utilities as a complete compatible editor yet.


## UWP 平台适配（进行中）

| 上游能力 | UWP 对应实现 | 状态 |
|---|---|---|
| Electron 文件选择对话框 | `FileOpenPicker` / `FileSavePicker` | 已接入 RPE JSON 单文件选择 |
| Node.js 文件文本读写 | `Windows.Storage.FileIO` | 已接入读取与原文保存 |
| JSON 解析入口 | `Windows.Data.Json.JsonObject` | 已做顶层字段检查与摘要读取 |
| Electron 用户数据目录 | `ApplicationData.Current.LocalFolder` / `LocalSettings` | 待迁移 |
| JSZip 谱包导入导出 | UWP ZIP API / `System.IO.Compression` 可用性评估 | 待迁移 |
| HTML Audio / WebAudio | `MediaPlayer` / `MediaPlayerElement` | 已接入本地音频选择与独立试听；同步、音效与混音待迁移 |
| Canvas 2D | Win2D 或 Direct2D | 待实现 |
| WebGL Shader | Direct3D / HLSL | 待实现 |
| Electron 主进程与 preload | UWP 页面、服务层与 WinRT API | 不直接移植，逐项重写 |

文件选择和文本读写是第一批平台适配，不代表导入、编辑、保存完整谱面流程已经完成。


## UWP rewrite implementation notes

The first application-layer pass adds a WinRT JSON document adapter, folder-based resource import, XAML Canvas chart preview/editing, basic note selection/deletion/history, and MediaPlayer timeline synchronization with a simplified judgement probe. These are functional first-pass replacements, not full equivalents of the upstream managers or renderer.

ZIP package handling is not implemented: the UWP folder importer copies only top-level files. Full recursive resource indexing, ZIP central-directory handling, complete RPE object validation/serialization, event-driven judge-line transforms, Direct3D shaders, and autoplay remain future work.


## Second UWP editor pass

The UWP editor now exposes note-type and note-property editing, an internal note clipboard, judge-line creation/removal with father-index repair, BPM insertion, basic event creation, block-area creation, structural validation, and event-driven lane preview. Resource folder import now recursively copies nested directories. The editor still does not implement ZIP extraction, the complete upstream rendering pipeline, exact easing/Bezier event rendering, shader execution, full judgement/autoplay, or full polygon-clipping operations.


## Judgement and recovery pass

Added a UWP-side RPE default recovery pass for missing top-level and judge-line fields, plus a standard C++ judgement engine with the upstream timing windows and a playback-driven autoplay toggle. This is a first judgement simulation, not a complete gameplay implementation: lane hit areas, drag/flick gesture requirements, hold tick scoring, combo/score rules and hit effects are not yet reproduced.


The JSON adapter now performs default recovery for common missing chart, metadata, judge-line, event-layer and note properties. This is intentionally non-destructive for unknown keys, but is not a complete schema validator or exact upstream object-model port.

Color and text extended events can now be authored in the UWP JSON adapter; the preview evaluator applies easing and cubic Bezier to numeric lane events.


## Direct source-port batch

Reference: PhiEdit-2573 master, particularly src/models/rpe/chart.ts, chartMeta.ts, note.ts, event.ts, eventLayer.ts, judgeLine.ts, blockArea.ts and src/managers/renderer/judge.ts, autoplay.ts, clipboard.ts, selection.ts, coordinate.ts, chartPackageLoader.ts and resourcePackageLoader.ts. Native ports: Core/RpeSchema.h, Core/JudgeLineTransform.h, Core/EditorOperations.h, Core/Judgement.h and Core/ZipPackage.h.

The RPE adapter preserves unknown fields while normalizing the known upstream schema. ZIP extraction uses miniz 3.x, distributed under the Unlicense/public-domain dedication; its source notices are retained in ThirdParty/miniz. Archive extraction rejects path traversal, limits entries to 20,000 and limits each extracted file to 256 MiB. The native transform and editor-operation modules are separated from XAML to allow independent testing. Full UI and GPU integration are still required.
