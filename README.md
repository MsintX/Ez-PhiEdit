# Ez:PhiEdit

**Ez:PhiEdit** 是基于 [Re:PhiEdit Next](https://github.com/kclg-YSJ/rpe-next) 的 Phigros 网页制谱器改版。项目保留原有的谱面编辑、事件、判定线、实时预览、音频与资源处理能力，并以 [FluentWeb](https://github.com/MsintX/FluentWeb) 重做 Web 界面与布局。

## 项目方向

- 以 Re:PhiEdit Next 的现有实现为基础，不从简化 Demo 重新实现制谱内核。
- 使用原生 HTML、CSS 和 JavaScript，面向浏览器与 GitHub Pages；不需要 Electron 桌面运行时。
- 使用 FluentWeb 的 Fluent 控件样式与原生控件适配器，重新组织导航、运输控制栏、编辑工具栏、谱面画布和属性检查器。
- 不提供外部插件/模组运行时、模组市场、AI Agent 或联机协作系统。
- 保留原项目许可证和来源声明；本项目及其派生部分遵循适用的非商业许可。

## 本地运行

需要 Node.js 22 或更新版本：

```sh
npm ci --omit=dev
npm start
```

浏览器访问终端显示的本地地址。GitHub Pages 构建由 `.github/workflows/pages.yml` 负责。

## 来源与许可

本项目基于 cmdysj 的 [Re:PhiEdit Next](https://github.com/kclg-YSJ/rpe-next) 修改。原项目许可证为 [PolyForm Noncommercial 1.0.0](LICENSE)，请在使用和再分发时遵守其条款，并保留 [NOTICE](NOTICE) 中的必要声明。

界面使用 [FluentWeb](https://github.com/MsintX/FluentWeb) 的 FluentHTML：`assets/fluentweb/fluent/fluent.css` 提供控件样式，`assets/fluentweb/MsintX.UI.js` 提供控件交互，`fluent-adapter.js` 将编辑器动态生成的原生控件接入 FluentHTML。Apache-2.0 许可证和来源说明保存在 `assets/fluentweb/`。原项目及第三方资源的权利归各自权利人所有。

Ez:PhiEdit 是非官方 Phigros 制谱工具，与 Phigros 官方无隶属关系。
