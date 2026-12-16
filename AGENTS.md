# MinSynth-SubNext 工作区约定

本目录是 **SubNext** 的正式工作区与架构存放位置。

## 依据文件

- `docs/requirements-answers.md`：需求问卷原始答案（63 项选择 + 3 条补充说明，全部视为已决）。
- `docs/architecture.md`：系统架构与实现约束，是后续开发的唯一架构依据。
- `docs/ui-controls.md`：完整控件与参数清单（v1.2 起 84 个，含 EG3），供 Standalone 参数界面使用；界面分区 / FigCraft 归入 v2 GUI 重制。
- `docs/diagrams/signal-flow.svg`、`docs/diagrams/modulation-and-control.svg`：矢量参考图。
- `docs/requirements-grill.html`：需求问卷（Studio Press 版）。

## 排版与文档渲染：统一使用 Studio Press

本项目所有涉及排版、文档渲染和可视化展示的内容，一律遵循 **Studio Press** 规范与视觉系统：

https://github.com/PuArchitect/studio-press

适用范围：HTML 文档、说明页、演示页、报告、导出的 PDF，以及后续新增的任何面向阅读的页面。

### 默认设置

- 在 `<html>` 上声明唯一主原型：`data-archetype="report"`（长文档 / 说明页，默认）、`deck`（16:9 演示）或 `brief`（轻量 A4 文书）。
- 视觉语汇默认：`data-vocab="mono-grid"`、`data-accent="mono"`、`data-radius="sharp"`、`data-status-style="dot"`、`data-view="final"`。
- 需要重点提亮时可启用单一主题色：`data-accent="surgical"`，通过 `--accent-custom` 指定一个颜色；文字类强调需同时提供对比度达标的 `--accent-text-custom`。
- 交付物为单文件离线 HTML（零外部请求、无 CDN、无外链字体 / 脚本 / 图片）；需要打印时再附矢量 PDF。

### 硬约束（写 CSS / HTML 时逐条检查）

- 字重只用 `300` / `400` / `500`；`300` 仅用于 ≥ 24px 的大标题或大号指标，正文和小字用 `400` / `500`；禁止 `600` 及以上。
- 字号只用六档模块化变量：`--fs-micro`（13px）/ `--fs-eyebrow`（14px）/ `--fs-sm`（14.5px）/ `--fs-body`（16px）/ `--fs-h3`（19px）/ `--fs-h2` / `--fs-h1`；任何文本不得小于 13px。
- 圆角只用 `0px`；只有 6px 状态圆点 / 数据图圆点可用 `50%`。
- 不使用渐变、发光、阴影卡片；层次靠 1px 细线和留白。
- 状态标记用 6px 实心圆点 + 纯文字，不用半透明底色加描边的方框。
- 表格只保留横线，不要竖线和四边外框；数字列开 `tnum` 右对齐。
- 正文与标题开启 `text-wrap: pretty` 与 `font-feature-settings: "palt" 1, "tnum" 1`。
- 中文写作平实具体，禁用“赋能、抓手、底盘、转译、闸门、闭环、不是 X 而是 Y、不只是 X 更是 Y”等套话。
- 页面文案里不要保留 `localhost` 路径或未处理的审阅标记。

### 项目内参考实现

- `docs/requirements-grill.html`：Studio Press `report` + `mono-grid` + 单一强调色 `#EB4433` 的单文件离线实现，包含完整的 `@layer reset, constitution, vocabulary, components, archetype, print, review` 样式基线。

## 工程约定（摘要）

- 构建：CMake + JUCE 7.0.15-security（GPLv3 开源路径；源码已部署在 `third_party/JUCE/7.0.15-security`，也可由 `SUBNEXT_JUCE_DIR` 指定；不使用 MinSynth 的 JUCE 9.0.5 / AGPLv3），自写全部 DSP，不引第三方 DSP 库。
- 版本现状：v1.0 已验收发布（GitHub `Subtractive-Next`）；v1.2 进行中——EG3 自由调制源 + 经典模拟风指数包络（Attack 线性，Decay / Release 指数 90% 语义）。VST3、界面分区、FigCraft 归入 v2 GUI 重制。
- 许可：GPLv3（与 JUCE 7 的 GPLv3 开源路径兼容）；见 `docs/architecture.md` 第 0 节与第 13 节。
- 音频线程禁止动态内存分配、加锁、文件 IO 与日志。
- 版本验收后（固定流程）：核对 `docs/architecture.md` 与 `docs/ui-controls.md` 与实现同步——参数计数、算法 / 曲线描述、里程碑与变更记录、Changelog——并随版本提交推送。
