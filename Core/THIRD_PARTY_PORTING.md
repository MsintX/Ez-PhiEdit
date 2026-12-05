# PhiEdit-2573 portable-code migration

The Core port is derived from PhiEdit-2573 (Copyright © 2025 程序小袁_2573), licensed under MIT; see repository-root LICENSE.

This migration targets portable data and algorithm layers. Browser/UI/runtime-specific modules (Vue components, Electron preload/main process, DOM/Canvas/WebGL rendering, WebAudio, OffscreenCanvas, HTMLImageElement, FFmpeg process orchestration, file dialogs, OS integration and Windows-specific interaction) are intentionally not copied as if they were portable. They require UWP/WinUI, Direct2D/Direct3D, Media Foundation/WinRT, or another platform adapter.

The files in this directory are a C++ port/reimplementation, not a byte-for-byte or behavior-complete translation. In particular, the polygon boolean/offset geometry engine, full event interpolation and event sorting/caching, complete RPE/official JSON validation and serialization, package loading, chart conversion, rendering, autoplay, video export and the editor's complete history/clipboard commands remain outstanding. Do not treat these utilities as a complete compatible editor yet.
