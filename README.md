# SubNext（Subtractive-Next）

MinSynth 子项目：一台现代、干净的 2 OSC + Noise 减法合成器。v1.0 为试水版，仅交付 Windows x64 Standalone 与原生功能界面；VST3、FigCraft 设计稿与最终 UI 在 v1.0 功能验证通过后推进。

- 状态：**v1.0 功能验收通过（2026-12-15）**。M0–M5 全部完成：完整音色链 / 调制 / FX1–FX2 / Master / 78 参数 APVTS / JSON 预设与上一下一 / Standalone 硬件 MIDI 直连。界面分区与 VST3 归入 v2（GUI 重制）；M6 / FigCraft 流程随 v2 启动。
- 回发镜像：已验收的 `src/dsp`（振荡器 / 滤波器 / 噪声 / 包络 / LFO / 公共工具）镜像到 `E:\MinSynth\modules\subnext-dsp\`；GPLv3 的 JUCE 7.0.15-security 镜像到 `E:\MinSynth\third_party\JUCE\7.0.15-security\`（见该目录 README 的许可对照）。效果器待 M4 验收后回发。
- 需求答案：`docs/requirements-answers.md`
- 架构文档：`docs/architecture.md`
- 控件清单：`docs/ui-controls.md`
- 矢量参考图：`docs/diagrams/`
- 问卷（Studio Press 版）：`docs/requirements-grill.html`

## 技术栈

- CMake + JUCE 7.0.15-security（GPLv3 开源路径；**JUCE 源码不入库**——从上游标签 `7.0.15-security` 下载后放到 `third_party/JUCE/7.0.15-security`，或用 CMake 变量 `SUBNEXT_JUCE_DIR` 指定；不使用 MinSynth 的 JUCE 9.0.5）
- 全部 DSP 自写，零第三方 DSP 依赖
- C++17 基线，目标 Windows 64-bit

## 许可说明

项目按 GPLv3 发布，使用 GPLv3 开源路径的 JUCE 7.0.15-security（GPLv3 / 商业双许可）。不使用 AGPLv3 的 JUCE 9.0.5。详见 `docs/architecture.md`。
