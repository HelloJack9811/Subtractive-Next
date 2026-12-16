# SubNext（Subtractive-Next）

SubNext 是一台运行在 Windows 上的乐器合成器（Standalone），主打现代、干净、可预期的数字减法音色。全部 DSP——振荡器、滤波器、包络、调制与效果器——均为自写实现，基于 GPLv3 路径的 JUCE 7.0.15-security 构建，不依赖任何第三方 DSP 库。

设计上它保持简单与直接：固定音色链（OSC1 + OSC2 + Noise → HPF → LPF → Amp → FX1 → FX2 → Master），明确的参数，逐采样计算的调制，以及确定性行为——相同输入必然得到相同输出。

## 功能特性

- 完整音色链：OSC1 + OSC2 + Noise → Mix → HPF → LPF → Amp → FX1 → FX2 → Master（软限幅兜底）
- 16 复音；Poly / Mono / Legato 三种发声模式；标准 Sustain 延音
- 2 振荡器 × 5 档波形（PolyBLEP 抗混叠）+ White / Pink 噪声（每声部独立生成）
- 2 × 12 dB/oct ZDF-SVF 滤波器（可共振到自激，各带 Keytrack）
- 3 台经典模拟风指数包络发生器（Amp EG / EG2 / EG3）：Attack 线性，Decay / Release 指数
- 8 源调制系统（LFO1 / LFO2 / EG2 / EG3 / Velocity / ModWheel / Expression / Keytrack）：Destination 模式逐采样计算，深度按目标自然单位显示
- FX1：Chorus / Ensemble / Phaser 四选一（切换模式重置参数）；FX2：立体声延迟（Link / Ping-Pong / Tone / Tempo Sync）
- 84 个参数全部进 APVTS；JSON 预设（.subnext）保存 / 加载 / 上一 / 下一
- Standalone 直接连接硬件 MIDI 键盘演奏

## 下载与构建

需要 CMake ≥ 3.22、C++17 编译器（MSVC x64）与 JUCE 7.0.15-security（GPLv3 开源路径；源码不入库，请从上游标签下载）：

```bash
git clone https://github.com/HelloJack9811/Subtractive-Next.git
cd Subtractive-Next
# 将 JUCE 7.0.15-security 源码放到 third_party/JUCE/7.0.15-security
# （或构建时用 -DSUBNEXT_JUCE_DIR=<JUCE 源码路径> 指定）
cmake --preset vs2022-x64
cmake --build build --config Release
build\SubNext_artefacts\Release\Standalone\SubNext.exe
```

测试与离线渲染验证：

```bash
build\Release\subnext_tests.exe
build\Release\subnext_render.exe <输出目录>
```

## 使用

- 运行 Standalone，连接硬件 MIDI 键盘即可演奏（CC1 / CC11 / 弯音 / 延音踏板均受支持）。
- 预设保存在 `Documents\SubNext\Presets`，顶部预设栏支持保存 / 另存为 / 加载 / 上一 / 下一。
- 参数界面覆盖全部 84 个参数；FX1 切换模式时该模式参数自动重置为默认值。

## Changelog

#### v1.2（2026-12-16）

* 新增 EG3 自由调制源（与 EG2 同规格，含独立 Destination / Depth 路由）；调制源 7 → 8，参数 78 → 84
* 全部包络（Amp EG / EG2 / EG3）改为经典模拟风指数曲线：Attack 保持线性，Decay / Release 为指数衰减，时间参数按「达到目标约 90% 的时长」解释，末端数值吸附；预设版本 v1 → v2 自动迁移（旧预设 EG3 填默认值）
* README 重写（dexed 风格）

#### v1.0（2026-12-15）

* 首发：完整音色链（2 OSC + Noise → HPF/LPF → Amp → FX1 → FX2 → Master 软限幅）
* 16 复音 / Mono / Legato / Sustain；7 源 Destination 调制；FX1 四模式（Chorus / Ensemble / Phaser / Off）；FX2 双延迟（Ping-Pong / Tone / Tempo Sync）
* 78 参数 APVTS、JSON 预设、Standalone 硬件 MIDI 直连；全套单元测试与离线渲染用例

## 文档

- 架构文档：`docs/architecture.md`
- 控件与参数清单：`docs/ui-controls.md`
- 需求记录：`docs/requirements-answers.md`
- 验收页：`docs/acceptance-m1m3.html`（M1–M3）、`docs/acceptance-m4.html`（M4）

## 许可

GPLv3。JUCE 7.0.15-security 以 GPLv3 开源路径使用（其商业许可对需要闭源集成的场景仍然可用）。本仓库不包含 JUCE 源码。
