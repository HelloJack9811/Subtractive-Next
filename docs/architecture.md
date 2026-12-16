# SubNext 架构设计

| 项目 | 内容 |
| :--- | :--- |
| 版本 | v1.0（试水版：仅 Standalone + 原生功能界面；设想阶段不单独升级版本号） |
| 日期 | 2026-12-15（2026-12-14 初稿；按试水范围与 GPL JUCE 澄清修订） |
| 工作区 | `E:\MinSynth-SubNext\` |
| 需求依据 | `docs/requirements-answers.md`（63 项选择 + 3 条补充说明，66 题全部视为已决） |
| 相关文档 | `docs/ui-controls.md`、`docs/diagrams/signal-flow.svg`、`docs/diagrams/modulation-and-control.svg` |

> 本文档是 SubNext 第一版（v1.0）的开发基准。设想阶段的需求调整直接并入本文，不单独升级文档版本号。

---

## 0. 问卷核对与冲突处理

开始设计前先核对答案，处理问卷里互相矛盾或由补充说明改写的几处：

| 项目 | 问卷痕迹 | 本文采用的处理 |
| :--- | :--- | :--- |
| LPF Drive | D3、D4 未选；补充写“先放弃 drive，滤波器只保留常规参数” | **取消 Drive**，滤波器只有 Cutoff / Resonance / Keytrack；没有 Drive 参数、没有 Drive 调制目标、不过采样。 |
| Via / 乘法路由 | A5、G1、J3 的选项文字带 Via；G6 明确选“不支持：Modwheel 直接调目标就够，不需要乘法” | **不做 Via**。调制路由中没有乘法项；A5、J3 里出现的 Via 字样按 G6 修正。 |
| 调制路由（2026-12-14 需求变更） | 问卷 G1 / G2 原选择 8 个固定路由槽（Source → Target → Amount） | **改为 Destination 模式**：7 个调制源各自只有一个 `destination` 与一个 `depth`；取消 8 槽路由器与槽位表。多个源仍可指向同一目标相加；G3 / G4 / G5 / G6 / G7 继续适用，G1 / G2 的槽位设计由本方案取代。 |
| Keytrack | D5 为每个滤波器加 Keytrack 旋钮；F5 又把 Keytrack 选为路由源 | **两者都保留**：HPF、LPF 各有专用 Keytrack 旋钮（0–100%）；Keytrack 同时可作为路由源，供其他目标使用。 |
| Amp 包络重触发 | E3 选“可切换 Reset / Legato” | Amp EG 增加 `amp.env_trigger`（Reset / Legato）；EG2 按 E4 在 Note On 时正常重触发。 |
| FX1 模式切换 | H1 选“切换模式时参数重置为该模式默认值” | 进入某个模式时，该模式的参数组立即写入默认值；不记忆上次离开时的值。 |
| 力度与 VCA | E2 内置 Velocity Sensitivity 硬连 VCA，Velocity 仍可路由 | VCA 增益 = `Amp EG × Velocity Gain × Amp Level（含路由调制）`。 |
| 交付形态（2026-12-15 范围收敛） | A2 原选择 VST3 + Standalone；J1 / J5 原流程包含 FigCraft 设计稿与最终重绘 | **v1.0 只交付 Standalone（Windows 64-bit）与原生功能界面（UI-1）**，用于试水并验证 SubNext 功能可用。VST3 构建、DAW 宿主验证、FigCraft 设计稿 / 交互原型与最终自绘 UI（原 UI-2 / UI-3）推迟到 v1.0 功能验证通过之后启动。 |
| UI 流程 | J1 补充：先提供原生界面与必需控件清单 → 在 FigCraft 画设计稿并做交互原型 → 最后重绘 UI；J5 补充“见 J1” | 引擎、参数层与 UI 完全解耦。v1.0 只先行交付 `docs/ui-controls.md` 与功能性原生界面（UI-1）；FigCraft 设计稿与最终重绘在 v1.0 证实功能可用后启动。J5 的“可缩放”归入后续最终 UI 阶段，不作为 v1.0 验收条件。 |
| LFO / Delay 同步档位 | F2 补充 whole / 2nd / 4th / 8th / 16th / 32nd；I2 的 Delay 同步未单列档位 | 两者共用同一组 6 档直分：`1/1`、`1/2`、`1/4`、`1/8`、`1/16`、`1/32`（不含附点与三连音）。 |
| 许可与 JUCE 版本（2026-12-15 确认） | A6 选“开源 GPLv3 —— 与 JUCE GPL 条款兼容”；MinSynth 现有 JUCE 9.0.5 为 AGPLv3 或商业许可 | **改用 GPLv3 的 JUCE 7.0.15-security（GPLv3 / 商业双许可，本项目走 GPLv3 开源路径）**，不使用 MinSynth 的 JUCE 9.0.5。项目按 GPLv3 发布；见第 1.3 节与第 13 节。 |
| 屏幕键盘（2026-12-15 变更） | A5 勾选“Standalone 屏幕键盘” | **取消屏幕键盘**：用户直接连接硬件 MIDI 键盘，Standalone 的 MIDI 设备输入统一进 `MidiBuffer` 处理路径。 |
| 包络曲线与 EG3（2026-12-16 变更，v1.2） | E1 线性 ADSR；EG2 为唯一自由包络源 | **全部包络（Amp EG / EG2 / EG3）改用经典模拟风指数曲线**：Attack 保持线性，Decay / Release 为指数衰减，ms 语义为「达到目标约 90% 的时长」，末端数值吸附；**新增 EG3 自由调制源**（与 EG2 同规格），调制源 7 → 8、参数 78 → 84；预设版本 v1 → v2 自动迁移。 |
| 界面分区与重绘（2026-12-15 定版） | J1 / J5 原流程：原生分组界面（UI-1）→ FigCraft 设计稿（UI-2）→ 最终重绘（UI-3） | **M5 验收通过后，用户决定界面分区推迟到 v2 GUI 重制**；v1.0 以预设栏 + Generic 参数界面交付，UI-1 / UI-2 / UI-3 全部归入 v2，当前不推进。 |
| 波形切换 | C2 选“立即切换，接受轻微咔哒” | 波形参数变化在下一个采样直接生效，不做交叉淡化。 |
| 噪声 | C8 每个声部独立生成；C7 White / Pink 离散切换、Level 可调制 | 每个 Voice 持有独立 PRNG 与粉噪声状态。 |

---

## 1. 产品边界

### 1.1 v1 必做

- 完整音色链：`OSC1 + OSC2 + Noise → Mix(×1/3) → HPF → LPF → Amp → FX1 → FX2 → Master → Output`，固定串联，不可重排。
- 16 声部复音；支持 `Poly`、`Mono`、`Legato` 三种发声模式；标准 Sustain 踏板逻辑。
- 2 个振荡器，各有 5 档离散波形（sine / triangle / 50% pulse / 25% pulse / saw），PolyBLEP 抗混叠，无 PWM，不参与调制。
- White / Pink 噪声，每声部独立生成，White / Pink 离散切换。
- 两个 12 dB/oct ZDF-SVF 滤波器（HPF → LPF），各自可共振到自激，各带 Keytrack 旋钮；无 Drive。
- Amp EG / EG2 / EG3：经典模拟风指数 ADSR（Attack 线性；Decay / Release 指数，90% 时长语义）。Amp EG 固定用于 VCA，EG2 / EG3 为自由调制源。
- 调制系统：LFO1、LFO2、EG2、EG3、Velocity、ModWheel、Expression、Keytrack 八个源；Destination 模式（每源 1 个 Destination + 1 个 Modulation 深度，单源单目标）；逐采样计算；深度按目标自然单位显示；多源可指向同一目标相加。
- FX1 全局总线：Off / Chorus / Ensemble / Phaser 四选一，切换模式时重置该模式参数为默认值。
- FX2 全局总线：立体声双延迟线，Link、Ping-Pong、Tone、Tempo Sync，Feedback 上限 95%。
- 主输出：Master Volume（FX2 之后）+ 软限幅保护；声部内单声道，FX1 起产生立体声。
- 全部参数注册为 APVTS 参数（v1.0 供原生界面与预设使用；后续加入 VST3 时全部暴露为宿主自动化参数）；JSON 状态与预设文件保存/加载；上一个 / 下一个预设。
- 参数界面：预设栏 + JUCE Generic 参数界面覆盖全部 84 个参数（v1.0 交付形态；分组面板 / 自绘 UI 归入 v2）。
- MIDI 输入：Standalone MIDI 设备直连（用户硬件键盘；屏幕键盘已取消，2026-12-15 变更）。
- CMake 构建；确定性 DSP 单元测试；无 GUI 离线渲染测试。
- v1.0 交付格式：仅 Standalone（Windows 64-bit）；VST3 推迟到 v1.0 功能验证通过之后。

### 1.2 明确不做（v1）

- 不做 VST3 构建、DAW 宿主自动化验证与插件合规检查（推迟到 v1.0 之后）。
- 不做 FigCraft 设计稿、交互原型与最终自绘 UI（推迟到 v1.0 证实功能可用之后启动）。
- 不做 Standalone 屏幕键盘（2026-12-15 变更：硬件 MIDI 键盘直连）。
- 不做 FM、Ring Mod、Sub Osc、第三振荡器、硬同步、Unison、PWM。
- 不做 Drive、滤波器过采样链、模拟漂移 / 随机 detune。
- 不做 LFO Delay / Fade-in、LFO 波形更多档位（只有 Sine / Triangle / Square）。
- 不做 Via / 乘法路由，不做单源多目标路由；不把 LFO Rate、波形、包络时间、FX 参数作为调制目标。
- 不做 Channel Aftertouch、Poly Aftertouch、MPE、MIDI Learn、任意 CC 映射。
- 不做工厂音色库 / 预设浏览器；不追求示波器 / 频谱等可视化。
- 不引入第三方 DSP 库。

### 1.3 平台与技术栈

- 操作系统：Windows 64-bit（首个目标）；核心代码保持平台无关。
- 构建：CMake（本机 4.4；JUCE 7 要求 ≥ 3.22），C++17 基线。
- 框架：JUCE 7.0.15-security（GPLv3 开源路径；上游标签 `7.0.15-security`，2026-12-07 发布，JUCE 7 系列的 GPLv3 安全补丁版）。不使用 `E:\MinSynth\third_party\JUCE\9.0.5`（JUCE 9 为 AGPLv3）。
- 源码位置：已部署在 `E:\MinSynth-SubNext\third_party\JUCE\7.0.15-security`（GPLv3）；也可通过 CMake 缓存变量 `SUBNEXT_JUCE_DIR` 指向外部 GPLv3 JUCE 7 源码树。
- 许可：项目代码按 GPLv3 发布；JUCE 7 的 GPLv3 开源路径与项目许可一致。
- 依赖：JUCE 模块 + C++ 标准库；全部 DSP 自写。

---

## 2. 系统总览

### 2.1 分层

```
┌─────────────────────────────────────────────────────────────┐
│ 外壳层：SubNextAudioProcessor / PluginEditor / Standalone   │
│  · Standalone 封装（v1.0；后续 VST3），MIDI 缓冲，原生参数界面，│
│    原生功能界面（UI-1）与预设栏                              │
├─────────────────────────────────────────────────────────────┤
│ 参数与状态层：APVTS + ParameterLayout + PresetSerializer     │
│  · 全部参数、JSON 状态、预设文件、上一/下一预设（后续宿主自动化）│
├─────────────────────────────────────────────────────────────┤
│ 引擎层：SynthEngine + VoiceManager + Voice + Fx1/Fx2 + Master│
│  · 发声分配、Mono/Legato/Sustain、逐采样调制、全局总线效果     │
├─────────────────────────────────────────────────────────────┤
│ DSP 层：Oscillator / Noise / SvfFilter / Adsr / Lfo / Delay… │
│  · 纯 C++、无 JUCE 依赖、确定性、可单独单元测试               │
└─────────────────────────────────────────────────────────────┘
```

### 2.2 信号流

![SubNext 信号流图](diagrams/signal-flow.svg)

每个 Voice 内部保持单声道：

```
OSC1 ─┐
OSC2 ─┼─► Mix × 1/3 ─► HPF (ZDF-SVF) ─► LPF (ZDF-SVF) ─► VCA ─► mono
Noise ┘                                                      │
Amp EG ────────────────► VCA（× Velocity Gain × Amp Level）   │
                                                             ▼
                                        16 声部求和 ─► FX1 ─► FX2 ─► Master ─► Stereo Out
```

- `OSC1 / OSC2 / Noise` 各有 Level（0–100%，线性），混合后整体乘 `1/3` 预留动态余量。
- VCA 增益 = `Amp EG × Velocity Gain × clamp(Amp Level + 调制, 0, 1)`。
- 所有声部混合成单声道后送入全局 FX1；FX1 为单声道输入、立体声输出；FX2 与 Master 处理立体声。
- 信号链固定串联，无重排、无并联干湿分支。

### 2.3 调制与控制流

![SubNext 调制与控制图](diagrams/modulation-and-control.svg)

```
MIDI 设备 ─► VoiceManager（Note On/Off、Sustain、Mono 栈、窃音）
               └► ControllerState（ModWheel、Expression、Pitch Bend）
Voice 内：LFO1、LFO2、EG2、EG3、Velocity、Keytrack ─┐
全局：ModWheel、Expression ───────────────────┼─► 8 × (Destination, Depth)（逐采样，加法）
                                              │        │
                                              │        ▼
                                              │   11 个调制目标（Pitch / Level / Cutoff / Res / Amp Level）
                                              ▼
                                     Pitch Bend ─► Global Pitch（硬连线）
```

### 2.4 运行期数据流

1. 处理器收到音频块与 `MidiBuffer`（Standalone MIDI 设备 / 后续宿主 MIDI）。
2. 引擎按块读取参数快照（APVTS 原子值），更新连续参数平滑器；离散参数在块边界生效。
3. 引擎按 MIDI 事件时间戳把块切成子段，逐段渲染，保证音符事件采样级对齐。
4. 每个活跃 Voice 逐采样完成：更新 LFO / EG → 计算路由调制和 → 振荡器 → 噪声 → 混合 → HPF → LPF → VCA。
5. 所有 Voice 输出求和 → FX1 → FX2 → Master Volume → 软限幅 → 写入输出缓冲。
6. UI 只读写 APVTS 与 `PresetManager`，不直接访问引擎对象。

---

## 3. 工作区与源码骨架

### 3.1 建议目录（尚未生成代码文件，供实现时创建）

```
E:\MinSynth-SubNext\
├─ AGENTS.md
├─ README.md
├─ CMakeLists.txt
├─ CMakePresets.json
├─ third_party\
│  └─ JUCE\7.0.15-security\      ← GPLv3 JUCE 源码（或由 SUBNEXT_JUCE_DIR 指定）
├─ docs\
│  ├─ architecture.md            ← 本文件
│  ├─ ui-controls.md             ← 控件与参数清单（84 个参数）
│  ├─ requirements-answers.md
│  ├─ requirements-grill.html
│  └─ diagrams\
│     ├─ signal-flow.svg
│     └─ modulation-and-control.svg
├─ src\
│  ├─ dsp\                       ← 纯 C++，不依赖 JUCE
│  │  ├─ Oscillator.h/.cpp       ← 5 档波形 + PolyBLEP + 相位
│  │  ├─ Noise.h/.cpp            ← White/Pink、PRNG
│  │  ├─ SvfFilter.h/.cpp        ← TPT/ZDF SVF，12 dB/oct
│  │  ├─ Adsr.h/.cpp             ← 经典模拟风指数 ADSR 状态机
│  │  ├─ Lfo.h/.cpp              ← Sine/Triangle/Square、相位
│  │  ├─ DelayLine.h             ← 分数延迟线（线性/三次插值）
│  │  ├─ Chorus.h/.cpp           ← 两路 BBD 风格
│  │  ├─ Ensemble.h/.cpp         ← 三路 BBD 风格
│  │  ├─ Phaser.h/.cpp           ← 6 级全通移相
│  │  ├─ DelayFx.h/.cpp          ← 立体声双延迟线 + Ping-Pong + Tone
│  │  └─ SoftLimiter.h           ← 输出软限幅
│  ├─ engine\
│  │  ├─ EngineTypes.h           ← VoiceId、NoteEvent、ModSource/Target 枚举
│  │  ├─ EngineParams.h/.cpp     ← 参数快照结构、默认值、范围常量
│  │  ├─ ControllerState.h/.cpp  ← ModWheel / Expression / Pitch Bend / Sustain
│  │  ├─ ModDestinations.h/.cpp  ← 7 源 Destination/Depth 求值与自然单位映射
│  │  ├─ Voice.h/.cpp            ← 单声部：振荡器、噪声、滤波器、包络、LFO、VCA
│  │  ├─ VoiceManager.h/.cpp     ← 16 声部、Mono/Legato 栈、窃音、Sustain
│  │  ├─ Fx1Processor.h/.cpp     ← 模式切换 + Chorus/Ensemble/Phaser/Off
│  │  ├─ Fx2Processor.h/.cpp     ← Delay 封装与参数平滑
│  │  ├─ MasterStage.h/.cpp      ← Master Volume + Soft Limiter
│  │  └─ SynthEngine.h/.cpp      ← 渲染循环、MIDI 分段、全局总线
│  ├─ params\
│  │  ├─ ParameterIDs.h          ← 全部参数 ID 常量（唯一命名来源）
│  │  ├─ ParameterSpecs.h/.cpp   ← 84 个参数的规格表（范围/默认/单位/选项）
│  │  ├─ ParameterLayout.cpp     ← 生成 juce::AudioProcessorValueTreeState::ParameterLayout
│  │  ├─ PresetSerializer.h/.cpp ← JSON 读写、自然值与工程值转换、版本迁移
│  │  └─ PresetManager.h/.cpp    ← 预设文件、上一/下一个
│  ├─ plugin\
│  │  ├─ SubNextAudioProcessor.h/.cpp
│  │  ├─ SubNextAudioProcessorEditor.h/.cpp
│  │  └─ PluginProcessor.cpp     ← createPluginFilter / 格式封装
│  └─ ui\                        ← v1.0：原生功能界面（UI-1）；最终自绘 UI 推迟到 v1.0 之后
└─ tests\
   ├─ TestMain.cpp
   ├─ OscillatorTests.cpp
   ├─ NoiseTests.cpp
   ├─ FilterTests.cpp
   ├─ EnvelopeTests.cpp
   ├─ LfoTests.cpp
   ├─ ModulationTests.cpp
   ├─ VoiceManagerTests.cpp
   ├─ EffectsTests.cpp
   ├─ SerializationTests.cpp
   └─ OfflineRenderTests.cpp
└─ tools\
   └─ render\OfflineRenderMain.cpp
```

### 3.2 CMake 目标

| 目标 | 类型 | 依赖 | 作用 |
| :--- | :--- | :--- | :--- |
| `subnext_dsp` | 静态库 | C++ 标准库 | 振荡器、噪声、滤波器、包络、LFO、延迟线、Chorus、Ensemble、Phaser、DelayFx、SoftLimiter。不依赖 JUCE，便于确定性单测。 |
| `subnext_engine` | 静态库 | `subnext_dsp`、JUCE `juce_core` / `juce_audio_basics` / `juce_data_structures` | Voice、VoiceManager、ModDestinations、Fx1/Fx2、MasterStage、SynthEngine、EngineParams。 |
| `subnext_params` | 静态库 | `subnext_engine`、JUCE `juce_audio_processors` / `juce_data_structures` | 参数 ID、规格表、APVTS 布局、JSON 序列化、预设管理。 |
| `SubNext` | Standalone 目标（v1.0） | 以上三个库；JUCE `juce_audio_basics`、`juce_audio_processors`、`juce_audio_utils`、`juce_gui_basics`、`juce_gui_extra`、`juce_dsp`（仅用于基础工具，不使用其 DSP 算法也可） | `juce_add_plugin(... FORMATS Standalone ...)`；产物 `SubNext.exe`。VST3 在 v1.0 功能验收通过后再加入 `FORMATS`。 |
| `subnext_tests` | 可执行文件 | `subnext_dsp`、`subnext_engine`、`subnext_params`、JUCE UnitTest | 控制台测试运行器。 |
| `subnext_render` | 可执行文件 | `subnext_engine`、`subnext_dsp`、`subnext_params` | 无 GUI 离线渲染测试：内置预设与 MIDI 序列，输出 WAV 与校验信息。 |

要点：

- `CMakeLists.txt` 设置 `cmake_minimum_required(VERSION 3.22)`，`CMAKE_CXX_STANDARD 17`。
- JUCE 接入方式：使用 GPLv3 的 JUCE 7.0.15-security。优先 `add_subdirectory(third_party/JUCE/7.0.15-security)`；若暂不复制，可用缓存变量 `SUBNEXT_JUCE_DIR` 指向外部 GPLv3 JUCE 7 源码树。禁止指向 `E:/MinSynth/third_party/JUCE/9.0.5`（AGPLv3）。确定统一方式后写进 `CMakePresets.json`。
- `juce_add_plugin` 关键字段：`FORMATS Standalone`（v1.0；VST3 后续加入）、`IS_SYNTH TRUE`、`NEEDS_MIDI_INPUT TRUE`、`NEEDS_MIDI_OUTPUT FALSE`、`IS_MIDI_EFFECT FALSE`、`COPY_PLUGIN_AFTER_BUILD FALSE`（本机测试时可改）、`PLUGIN_MANUFACTURER_CODE` / `PLUGIN_CODE` 使用自定四字符码。
- 平台特殊项集中在 `CMakeLists.txt` 与 `plugin/PluginProcessor.cpp`，核心库不出现 `JUCE_STANDALONE`、`JUCE_WINDOWS` 等条件编译。

---

## 4. 参数与状态层

### 4.1 参数模型

- 唯一命名来源：`src/params/ParameterIDs.h`，全项目不得散落字符串字面量。
- 参数规格表：`ParameterSpecs` 为每个参数定义 ID、显示名、类型、范围、步进、默认值、单位、是否对数、选项键列表。
- 共 **84 个参数**，全部注册到 `juce::AudioProcessorValueTreeState`（包括 8 个调制源的 Destination / Depth 与 FX1 / FX2 的全部参数）。v1.0 中 APVTS 供原生界面与预设使用；后续加入 VST3 时全部参数自动暴露为宿主自动化参数。完整清单与范围见 `docs/ui-controls.md`。
- 参数分类：
  - 浮点连续参数：`AudioParameterFloat`（线性或对数范围，`NormalisableRange` 自定义对称/对数映射；显示字符串给单位）。
  - 整数离散参数：`AudioParameterInt`（Octave、Semi）。
  - 选项参数：`AudioParameterChoice`（波形、Source、Target、模式、分频、ADSR 触发模式等），选项键与显示名分开定义，JSON 使用稳定键。
  - 布尔参数：`AudioParameterBool`（Link、Ping-Pong、Key Sync、Tempo Sync 开关等）。
- 调制深度（Depth）：每个调制源各有一个，APVTS 中统一存归一化 `-1..+1`；显示按当前 Destination 换算为自然单位（见 7.4）。这满足 G3 的“自然单位显示”，同时让每个源只有一个可自动化的深度参数。
- 参数变化通过 APVTS 原子值进入引擎；引擎在块首创建 `EngineParams` 快照，不持有 APVTS 指针。

### 4.2 离散参数与连续参数的平滑

| 类别 | 处理 |
| :--- | :--- |
| 连续参数（Level、Tuning、Cutoff、Resonance、Mix、Feedback、Time、Volume、调制源 Depth 等） | 块首读取目标值，逐采样一阶或线性平滑；平滑时间按类别配置（约 5–20 ms；Delay Time 约 50 ms；Cutoff 在对数域平滑）。 |
| 离散参数（波形、LFO 形状、Destination、FX1 模式、分频、开关） | 块边界更新到引擎快照；中途变化从下一块生效。波形按 C2 立即切换，不做交叉淡化。 |
| 调制求值 | 源值（LFO/EG 等）与深度逐采样计算；Depth 经过平滑后与源值相乘，加到平滑后的目标基准值上。 |

平滑器常数集中在 `src/engine/EngineParams.h`，用测试锁定行为（无拉链噪声、预设切换后稳定）。

### 4.3 参数快照（`EngineParams`）

- 纯数据结构，字段使用自然单位（Hz、ms、百分比、分贝、枚举）。
- 包含：
  - 全局：`voiceMode`、`ampEnvTrigger`、`pitchBendRange`、`bpm`、`masterVolumeDb`。
  - OSC1 / OSC2 / Noise 全部参数。
  - HPF / LPF 全部参数。
  - Amp EG、EG2、EG3 全部参数。
  - LFO1 / LFO2 全部参数。
  - 8 个调制源各自的 `destination` 与 `depthNorm`；块首预计算每个源的有效标志与 `depthScaled = depthNorm × targetFullScale[destination]`（Destination 为 None 时 depthScaled = 0）。
  - FX1 当前模式与该模式参数；FX2 全部参数。
- 引擎测试可以直接构造 `EngineParams`，不依赖 APVTS 或 JUCE 处理器；这是离线渲染与单元测试的基础。

### 4.4 JSON 状态与预设

- 统一格式：

```json
{
  "format": "subnext.preset",
  "version": 2,
  "name": "Init",
  "parameters": {
    "voice.mode": "Poly",
    "pitchbend.range": 2.0,
    "global.bpm": 120.0,
    "master.volume": 0.0,
    "osc1.wave": "Saw",
    "osc1.octave": 0,
    "osc1.semi": 0,
    "osc1.fine": 0.0,
    "osc1.level": 100.0,
    "lfo1.destination": "None",
    "lfo1.depth": 0.0,
    "lfo2.destination": "None",
    "lfo2.depth": 0.0,
    "eg2.destination": "None",
    "eg2.depth": 0.0,
    "velocity.destination": "None",
    "velocity.depth": 0.0,
    "modwheel.destination": "None",
    "modwheel.depth": 0.0,
    "expression.destination": "None",
    "expression.depth": 0.0,
    "keytrack.destination": "None",
    "keytrack.depth": 0.0,
    "fx1.mode": "Off"
  }
}
```

- 取值规则：
  - 浮点参数写自然单位数值（如 Hz、ms、dB、百分比数值 0–100），不是归一化后的 0–1。
  - 选项参数写稳定选项键（例如 `"Saw"`、`"Lfo1"`、`"GlobalPitch"`），不写本地化显示名。
  - 整数写整数，布尔写 `true/false`。
  - 调制源 Depth 写归一化 `-1..+1`；Destination 写选项键（`None`、`Osc1Pitch` 等）。UI 按目标显示自然单位，JSON 固定存归一化深度，避免目标切换后歧义。
- 读取规则：
  - 缺失字段填默认值；未知字段忽略；非法值钳制到范围或回退默认值；损坏 JSON 不修改当前状态。
  - `version` 小于当前版本时走迁移函数 `PresetMigration::migrate(json, fromVersion)`；当前 `version = 2`（v2 新增 EG3，v1 预设加载时 EG3 各字段填默认值）。
- 处理器状态：`getStateInformation` 输出同一结构的 JSON（`format: "subnext.state"`，同样带 `version`）；`setStateInformation` 解析后应用到 APVTS 与引擎。v1.0 中该接口用于 Standalone 状态保存，后续 VST3 直接复用为宿主状态保存。
- 预设文件：扩展名 `.subnext`，内容为 UTF-8 JSON；`PresetManager` 负责保存、加载、导入导出与上一个 / 下一个。
  - 不含工厂音色库。
  - “上一个 / 下一个”在用户预设目录（默认 `Documents\SubNext\Presets`，可在设置里改）内按文件名排序循环切换；目录为空时按钮无效。
  - 预设只保存参数；播放状态、当前 MIDI 音符不写入预设。

### 4.5 FX1 模式切换的参数重置

H1 要求切换到某个模式时，该模式参数重置为默认值。实现分两处：

1. **音频线程**：`Fx1Processor` 检测 `fx1.mode` 变化，立即用 `Fx1Defaults::forMode(newMode)` 重置内部 DSP 参数（平滑到默认值，避免咔哒），本块生效。
2. **参数层**：处理器在消息线程通过 `AsyncUpdater` 把该模式参数组的 APVTS 值同步写成默认值，让 UI、APVTS 状态与导出 JSON 一致；写入时用守卫标志避免再次触发重置逻辑。

在 `setStateInformation` / 预设加载时直接应用 JSON 中的模式与参数，不触发“重置为默认值”。

---

## 5. 引擎与声部管理

### 5.1 类职责

| 类 | 职责 |
| :--- | :--- |
| `SynthEngine` | 实现 `processBlock` 的引擎侧逻辑：读取 `EngineParams`、构建参数快照、按 MIDI 采样时间分段渲染、汇总声部、调用 Fx1 / Fx2 / MasterStage。不依赖 JUCE 处理器。 |
| `VoiceManager` | 16 个预分配 Voice；处理 Note On / Off、Sustain、Mono / Legato 音符栈、窃音与淡出；维护每个 Voice 的 note 与 age。 |
| `Voice` | 每个声部的完整音频链与独立调制源状态（2 OSC、Noise、HPF、LPF、Amp EG、EG2、EG3、LFO×2、VCA、路由求值）。 |
| `ControllerState` | 全局控制器：ModWheel、Expression、Pitch Bend、Sustain 开关，平滑后的值供所有 Voice 使用。 |
| `ModDestinations` | Destination 模式求值：按 8 个调制源的源值与各自 Destination / Depth 计算各目标调制和；提供自然单位换算常量。 |
| `Fx1Processor` | 模式管理（Off / Chorus / Ensemble / Phaser）与对应 DSP 实例；模式切换重置默认值。 |
| `Fx2Processor` | 立体声延迟及参数平滑、Link、Ping-Pong、Tone、同步计算。 |
| `MasterStage` | Master Volume（dB 到线性、平滑）+ 软限幅。 |

### 5.2 MIDI 与键盘输入

- 输入：Standalone MIDI 设备缓冲（用户硬件键盘直连）；处理器接收通用 `MidiBuffer`，后续 VST3 宿主 MIDI 走同一路径。
- 通道：接收所有通道（Omni），不做通道过滤；v1 不区分 MPE 通道。
- 处理的消息：

| 消息 | 处理 |
| :--- | :--- |
| Note On（velocity > 0） | 交给 `VoiceManager::noteOn(note, velocity/127)`。 |
| Note Off / Note On（velocity = 0） | 交给 `VoiceManager::noteOff(note)`。 |
| CC1（Mod Wheel） | `ControllerState.modWheel = value / 127`，平滑。 |
| CC11（Expression） | `ControllerState.expression = value / 127`，平滑。 |
| CC64（Sustain） | `value >= 64` 为踩下；控制 Note Off 是否延迟到松开。 |
| Pitch Bend | 14-bit 合成到 `-1..+1`，平滑；硬连线到 Global Pitch（±`pitchbend.range` 半音）。 |
| CC120 / CC123（All Sound Off / All Notes Off） | 立即释放所有声部并清空 Mono 栈与延音队列。 |
| 其他 CC、Aftertouch、Poly Pressure、Program Change | v1 忽略（不报错）。 |

- 时间对齐：`MidiBuffer` 中的事件按采样偏移切分渲染子段；同一采样位置的事件按缓冲区顺序处理。
- MIDI 事件按采样位置切分渲染子段（5.2）。

### 5.3 发声模式与音符分配

- **Poly**：最多 16 个声部同时发声。
  - 分配顺序：优先空闲声部；没有空闲时窃音。
  - 窃音优先级（E6）：先选处于 Release 的声部（按开始 Release 的时间从早到晚），否则选发声最久的活跃声部。
  - 窃音过程：被抢占声部进入 `StealFade`，在 **3 ms**（2–5 ms 范围内）线性淡出到 0；新音符排队，淡出结束的同一采样开始触发，避免咔哒。
  - 同音重复：每个 Note On 分配独立声部；Note Off 释放最早分配且未释放的同音声部（允许复音叠同音）。
- **Mono**：只使用 1 个声部；最后按下的音优先（Last-Note Priority）。
  - 维护“按住键栈”：Note On 入栈并立即触发；Note Off 时若松开的是当前音，则回到栈中仍按住的最近一个音，并重新触发（Mono 模式）。
  - 重叠 Note On 时：Mono 模式重新触发 Amp EG、EG2、EG3，并重置振荡器相位到固定相位。
- **Legato**：同样单声部、Last-Note Priority，但重叠按键的 Note On **只改变音高**：不重新触发 Amp EG / EG2，不重置振荡器相位；发声包络从当前电平继续。
  - 没有滑音（Portamento）；音高变化在事件采样点立即生效。
  - 所有按键松开后再按下新音，视为新的乐句起点，正常触发。
- **Amp EG 重触发（E3）**：
  - `amp.env_trigger = Reset`：每次触发从 0 开始 Attack（默认）。
  - `amp.env_trigger = Legato`：触发时从当前包络电平开始 Attack，不跳回 0；由于线性 Attack 斜率为 `1/AttackTime`，从中间电平出发会更快到达 1。
  - EG2 不受该参数影响，每次触发从 0 重新开始。
- **Sustain 踏板（F7）**：
  - 踩下期间收到 Note Off：不释放声部，标记为“待释放”。
  - 松开踏板：所有待释放声部进入 Release；仍有按住的键保持在发声状态。
  - Mono / Legato 下，延音期间被松开的键从“按住键栈”移除，但当前音继续保持到踏板松开（标准延音行为）；踏板松开后按栈中仍按住的键决定当前音，否则进入 Release。

### 5.4 声部生命周期

```
Idle ──Note On──► Attack ──► Decay ──► Sustain
                    ▲                      │
                    │ Note Off             │ Note Off
                    │                      ▼
                 Release ◄─────────────────┘
                    │ EG 完成
                    ▼
                  Idle
```

- 窃音：任意发声状态 ──► `StealFade`（3 ms 淡出）──► 触发排队的新音符。
- 声部状态只在音频线程内修改；UI 与宿主（后续 VST3）不能直接触碰 Voice。
- 释放完成判定：Amp EG 进入 Idle（Release 段结束且电平到 0）后 Voice 回收到空闲池；EG2 / EG3 同时置 Idle。

---

## 6. 声部 DSP 设计

### 6.1 单采样处理顺序（每声部）

1. 更新 LFO1 / LFO2 / EG2 / Amp EG 状态。
2. `ModDestinations::evaluate`：取 8 个调制源的当前值与各自 `destination / depth`，累加各目标调制和。
3. 计算 OSC1 / OSC2 频率与相位步进，生成波形；生成噪声。
4. 混合三路并乘 `1/3`，得到 `mix`。
5. `mix → HPF → LPF`。
6. 计算 VCA 增益：`ampEnv × velocityGain × clamp(ampLevelBase + ampLevelMod, 0, 1)`，乘到滤波器输出，再乘窃音淡出增益。
7. 写入声部单声道累加缓冲。

参数约定：

- 采样率：按 `prepareToPlay` 传入的 `sampleRate` 计算，支持 44.1 / 48 / 88.2 / 96 kHz 及任意合理采样率；最大块长任意（内部按段渲染，不要求固定块大小）。
- 不做内部过采样；非线性只出现在振荡器边沿修正、滤波器自激限幅、输出软限幅。
- 每个 Voice 独立持有所有状态，不共享滤波器 / 振荡器 / 包络 / LFO / 噪声状态。

### 6.2 振荡器（C1、C2、C3、C5）

**波形（每振荡器 5 选 1，离散、不可调制、切换立即生效）**

| 选项键 | 波形 | 生成方式 |
| :--- | :--- | :--- |
| `Sine` | 正弦 | `sin(2π φ)` |
| `Triangle` | 三角 | 分段线性：`φ<0.25: 4φ`；`0.25≤φ<0.75: 2−4φ`；否则 `4φ−4`（0 → +1 → 0 → −1 → 0） |
| `Pulse50` | 50% 脉冲（方波） | 朴素脉冲 + PolyBLEP |
| `Pulse25` | 25% 脉冲 | 朴素脉冲 + PolyBLEP |
| `Saw` | 锯齿波 | `2φ − 1 − polyBlep(φ, dt)` |

- `φ ∈ [0,1)` 为相位，`dt = freq / sampleRate` 为相位增量。`freq` 限制在 `[8 Hz, min(20000 Hz, 0.45 × sampleRate)]`，避免超范围。
- **相位重置（C5）**：每次 Note On 触发时 `φ = 0`（同一固定相位）；Legato 模式重叠按键不重置相位；Mono 模式重新触发时重置。
- **PolyBLEP 修正**：

```
polyBlep(t, dt):
  if t < dt:        t' = t/dt;      return t' + t' - t'*t' - 1
  if t > 1 - dt:    t' = (t-1)/dt;  return t'*t' + t' + t' + 1
  else:                             return 0
```

- 50% / 25% 脉冲：先按占空比 `w ∈ {0.5, 0.25}` 输出 `+1`（φ < w）或 `−1`，在 φ = 0 的上升沿加 `polyBlep(φ, dt)`，在 φ = w 的下降沿减 `polyBlep(fmod(φ − w + 1, 1), dt)`。具体符号与幅度在实现时以测试（频谱混叠与零均值）校准。
- 正弦、三角不做边沿修正（谐波衰减足够快）。
- 相位切换波形不交叉淡化（C2）；不提供 PWM；不加入漂移（C6）。

**音高**

- 每个振荡器有参数：`octave`（−4..+4，整数）、`semi`（−12..+12，整数）、`fine`（−100..+100 音分）。
- 最终音高（单位：半音，MIDI 音符号连续值）：

```
pitchBase = noteNumber + bendSemitones + globalPitchMod + oscPitchMod
            + octave*12 + semi + fine/100
freq = 440 * 2^((pitchBase - 69) / 12)
```

其中：

- `bendSemitones = pitchBend × pitchbend.range`（硬连线到 Global Pitch）。
- `globalPitchMod` 来自 Global Pitch 目标；`oscPitchMod` 来自 OSC1 Pitch / OSC2 Pitch 目标。
- 路由调制单位为半音（见第 7 节）。
- Keytrack 本来就是音符音高的一部分（每个声部按 MIDI 音符发声）；路由源 `Keytrack` 是额外可接的调制量，不重复加在音高上，除非用户显式路由到 Pitch。

### 6.3 噪声（C7、C8）

- 每声部独立 PRNG（推荐 xorshift32 或 splitmix32 的 32 位状态），输出映射到 `[-1, +1]` 的白噪声；不同声部的初始种子不同（例如 `0x9E3779B9 * (voiceIndex + 1)` 或由引擎注入口令；测试可注入固定种子保证确定性）。
- 粉噪声（Pink）使用 Paul Kellet 经济型 3 极点近似：

```
b0 = 0.99765*b0 + white*0.0990460
b1 = 0.96300*b1 + white*0.2965164
b2 = 0.57000*b2 + white*1.0526913
pink = (b0 + b1 + b2 + white*0.1848) * 0.25
```

输出做范围与直流检查（测试校准缩放系数，保证峰值不超过 ±1、无明显直流偏移）。

- `noise.type`（White / Pink）离散切换；切换时保留/清零粉噪声状态的细节由实现固定：本文约定切换瞬间**清零粉噪声滤波器状态**并保留 PRNG 状态，避免旧状态混入。
- Noise Level 0–100% 独立参数，可被路由调制（百分比）。噪声随声部事件起停：声部空闲时不产生输出；Note On 后按当前相位 / PRNG 连续生成，不重置 PRNG 序列（保证每次起音的噪声不完全相同）；测试可用固定种子关闭随机性。

### 6.4 滤波器（D1、D2、D5）

两个独立滤波器串联：`HPF → LPF`，均为 **12 dB/oct TPT（ZDF）状态变量滤波器**，各自拥有：

| 参数 | 范围 | 说明 |
| :--- | :--- | :--- |
| Cutoff | 20 Hz – 20000 Hz（对数映射） | 基础截止频率；最终截止频率 = 基础值 × 路由调制（八度）+ Keytrack。 |
| Resonance | 0–100% | 映射到阻尼 `k`，100% 自激。 |
| Keytrack | 0–100% | 0% 不跟踪；100% = 截止频率随音高每八度移动 1 个八度。 |

**TPT SVF 核心方程**

```
g = tan(π * fc / sampleRate)
k = 2 * (1 - r)^2 + 0.0001          // 初值映射，r = Resonance 0..1；r=1 时 k≈1e-4 自激
a1 = 1 / (1 + g*(g + k))
a2 = g * a1
a3 = g * a2

v3 = input - ic2eq
v1 = a1*ic1eq + a2*v3
v2 = ic2eq + a2*ic1eq + a3*v3
ic1eq = 2*v1 - ic1eq
ic2eq = 2*v2 - ic2eq

lp = v2
hp = input - k*v1 - v2
bp = v1
```

- HPF 取 `hp`，LPF 取 `lp`。两个滤波器各自独立状态。
- **自激与稳定**：Resonance 到 100% 时 `k` 极小，滤波器进入自激。为防止自激幅度无界或共振峰过高，在共振反馈路径（`v1` / `bp` 项）加入极轻柔的软限幅（如 `tanh` 饱和，仅在高幅度时起作用），并做**适度增益补偿**：输出按 `1 / sqrt(1 + 2*r)`（初值，测试校准）缩放，使高共振时峰值音量可控，同时不明显着色低共振信号。
- **截止频率计算**：

```
baseOct   = log2(cutoffHz)
keyOct    = (keytrack / 100) * (noteNumber - 60) / 12
modOct    = routerCutoffMod（八度，来自路由）
fcOct     = baseOct + keyOct + modOct
fc        = clamp(2^fcOct, 20, min(20000, 0.45 * sampleRate))
```

- 逐采样更新 `fc` 与 `g`（调制逐采样）；用 `std::tan` 或经过测试验证的快速近似均可，前提是频率响应误差在测试容差内。
- LPF 不带输入过载或干净的 Drive；无 Drive 参数、无 Drive 调制目标。
- 启动时为静音状态（状态变量为 0）；不处理时为 0 输出，避免自激在没有音符时啸叫（Voice 不活跃时不渲染滤波输出）。

### 6.5 包络（E1、E3、E4、E5）

Amp EG、EG2 与 EG3（v1.2）共用同一个 ADSR 实现（`Adsr`），每声部独立实例。曲线为经典模拟风指数：Attack 线性上升；Decay / Release 为凸形指数衰减——ms 参数按「走完剩余距离的 90% / 降到起始值的 10%」解释，末端数值吸附（Decay 距 sustain < 0.001、Release 电平 < 1e-4）。

| 参数 | 范围 | 默认（Amp / EG2 / EG3） | 说明 |
| :--- | :--- | :--- | :--- |
| Attack | 1–10000 ms（对数） | 5 ms / 5 ms / 5 ms | 从 0 → 1 的线性上升。 |
| Decay | 1–10000 ms（对数） | 200 ms / 300 ms / 300 ms | 从 1 → Sustain 的指数衰减（decayMs 内走完剩余距离的 90%，末端吸附）。 |
| Sustain | 0–100% | 100% / 100% / 100% | 保持电平。 |
| Release | 1–10000 ms（对数） | 100 ms / 100 ms / 100 ms | Note Off 后从当前电平指数下降（releaseMs 后余 10%，末端吸附）。 |

- 曲线：**经典模拟风指数**（2026-12-16 变更，覆盖 E1 的线性选择）：Attack 保持线性；Decay / Release 指数衰减。不提供 Curve 旋钮。
- 状态：`Idle`、`Attack`、`Decay`、`Sustain`、`Release`。每采样更新一次。
- 斜率用每采样增量实现：`attackInc = 1 / (A_ms * 0.001 * sampleRate)`；Decay 负斜率 `(1 − S) / D`；Release 按当前电平与 `R` 计算到 0 的斜率（或 `level / releaseSamples`）。
- **触发行为**：
  - Amp EG：`amp.env_trigger = Reset` → 从 0 开始；`Legato` → 从当前电平继续上升（不跳变）。Note On 发生在 Release 段时，同样按该模式重新进入 Attack。
  - EG2 / EG3：每次触发（Note On 或被 Mono 重新触发）从 0 重新开始；Legato 重叠按键不触发。
- 包络参数不参与路由调制（E5），不作为调制目标。
- EG2 输出 0..1 单极性，作为调制源进入调制系统。
- 释放结束（电平 ≤ 0）后输出 0，并可被 VoiceManager 回收（由 Amp EG Idle 决定）。

### 6.6 VCA 与 Velocity（E2）

```
velocityGain = (1 - s) + s * velocity          // s = amp.velocity / 100, velocity ∈ [0,1]
ampLevel     = clamp(amp.level/100 + ampLevelMod, 0, 1)
vcaGain      = ampEnv * velocityGain * ampLevel * stealFadeGain
```

- `amp.level` 默认 100%；`ampLevelMod` 来自路由目标 Amp Level（±100%，叠加后钳制）。
- `stealFadeGain` 仅用于窃音淡出（3 ms 线性降到 0）；正常发声时为 1。
- Velocity 在 Note On 时锁存（`velocity = midiVelocity / 127`），不随其他音符变化；同时它也是路由源（见第 7 节）。

---

## 7. 调制系统

### 7.1 调制源

| 源 | 归属 | 范围 | 更新时机 | 说明 |
| :--- | :--- | :--- | :--- | :--- |
| LFO1 | 每声部独立 | −1..+1 | 逐采样 | Sine / Triangle / Square；自由 Hz 或 Tempo Sync；Key Sync。 |
| LFO2 | 每声部独立 | −1..+1 | 逐采样 | 同上，独立参数。 |
| EG2 | 每声部独立 | 0..+1 | 逐采样 | 指数 ADSR；Note On 重触发（Mono Legato 重叠按键不触发）。 |
| EG3 | 每声部独立 | 0..+1 | 逐采样 | 指数 ADSR（v1.2 新增自由调制源）；触发规则与 EG2 相同。 |
| Velocity | 每声部 | 0..+1 | Note On 锁存 | MIDI 力度 / 127。 |
| ModWheel | 全局（通道） | 0..+1 | 平滑 | CC1 / 127。 |
| Expression | 全局（通道） | 0..+1 | 平滑 | CC11 / 127。 |
| Keytrack | 每声部 | −1..+1 | 按音符计算 | `clamp((noteNumber - 60) / 48, -1, +1)`；中央 C 为 0，向上 4 个八度到 +1，向下 4 个八度到 −1。 |

不进入路由的信号：

- **Pitch Bend**：硬连线到 Global Pitch（`pitchbend.range` 默认 ±2 半音，范围 0–12）。
- **Sustain（CC64）**：音符开关逻辑，不是调制源。
- 没有 Channel Aftertouch / Poly Aftertouch / MPE（F9）。

### 7.2 LFO（F1、F2、F3、F4）

每个 LFO 参数：

- `shape`：Sine / Triangle / Square（双极 −1..+1）。Sine：`sin(2πφ)`；Triangle：同振荡器三角；Square：`φ < 0.5 ? +1 : −1`。
- `sync`（Bool）：`false` 用自由频率 `rate`（0.01–50 Hz，对数）；`true` 用 `division` 跟 BPM（v1.0 用 `global.bpm`；后续 VST3 优先宿主 BPM）。
- `division`：`1/1`、`1/2`、`1/4`、`1/8`、`1/16`、`1/32`（whole / 2nd / 4th / 8th / 16th / 32nd）。
- `key_sync`（Bool，默认开）：Note On 时把该 LFO 的相位重置为 0；关闭时保持该声部自己的 LFO 相位连续运行。
- 没有 Delay / Fade-in（F4）；LFO 的调制目标与深度由自身的 `lfoN.destination`、`lfoN.depth` 参数决定（Destination 模式，见 7.3）。

**相位与频率**：

- 每个 Voice 持有 LFO1、LFO2 各自独立的 `phase ∈ [0,1)`。
- 有效频率：`freq = sync ? (bpm / 60) / beatsPerCycle : rate`；`beatsPerCycle` 分别为 4、2、1、0.5、0.25、0.125（whole 到 32nd）。
- 每采样 `phase += freq / sampleRate`，回绕到 `[0,1)`。
- 每声部独立：16 个声部各自计算；Key Sync 关闭时相位在各声部内持续运行（初始化时从 0 开始，不因 Note On 重置）。
- Tempo 来源见 8.5。

### 7.3 Destination 模式（8 个调制源；G1 / G2 经本次变更修订）

本次需求变更把原“8 个固定路由槽”简化为 **每源单目标的 Destination 模式**（2026-12-14）：每个调制源只有 1 个 Destination 与 1 个 Modulation 深度；不再有全局槽位表，也没有 Source / Target 组合的中间层。

| 调制源（参数前缀） | Destination 参数 | Depth 参数 | 归属 |
| :--- | :--- | :--- | :--- |
| LFO1（`lfo1.`） | `lfo1.destination` | `lfo1.depth` | 每声部 |
| LFO2（`lfo2.`） | `lfo2.destination` | `lfo2.depth` | 每声部 |
| EG2（`eg2.`） | `eg2.destination` | `eg2.depth` | 每声部 |
| EG3（`eg3.`，v1.2） | `eg3.destination` | `eg3.depth` | 每声部 |
| Velocity（`velocity.`） | `velocity.destination` | `velocity.depth` | 每声部（Note On 锁存） |
| ModWheel（`modwheel.`） | `modwheel.destination` | `modwheel.depth` | 全局 |
| Expression（`expression.`） | `expression.destination` | `expression.depth` | 全局 |
| Keytrack（`keytrack.`） | `keytrack.destination` | `keytrack.depth` | 每声部 |

- **Destination**：选项，`None` + 11 个目标（见 7.4），默认 `None`。每个源有且只有一个 Destination；不同源可以指向同一个目标。
- **Depth**：浮点 −1..+1（归一化），默认 0；符号决定方向（反相）。UI 显示为当前 Destination 的自然单位；Destination 为 None 时显示 `—` 并禁用 Depth 控件（内部值保留；切换 Destination 时归一化 Depth 不变，显示单位随目标变化）。
- **音色面板位置**：LFO1、LFO2、EG2 的 Destination 与 Modulation 深度控件放在各自面板上；Velocity、ModWheel、Expression、Keytrack 放在 Controllers（演奏 / 控制源）区域，各有一对 Destination + Modulation 控件（Velocity 的 Amp Velocity Sensitivity 是独立的内置 VCA 灵敏度，不是路由）。
- **纯加法**：最终目标调制 = 所有有效源 `sourceValue × depthNorm × targetFullScale` 之和；多源同目标时相加后钳制。不支持 Via / 乘法（G6）。
- **逐采样求值**（G5）：在 Voice 的每个采样点，先更新 LFO / EG，再按 8 个源的当前值与配置累加目标调制和，再送入 DSP 目标。块首预计算 `dest[i]` 与 `depthScaled[i] = depthNorm[i] × targetFullScale[dest[i]]`；`dest[i] == None` 或 `depthScaled[i] == 0` 的源跳过。
- 8 个源的 `destination` 与 `depth` 都是 APVTS 参数（v1.0 供原生界面与预设使用；后续 VST3 可被宿主自动化，J3）；Init 预设所有源 Destination = None、Depth = 0（G7）。
- **与旧 8 槽方案的差别**：同一个源不能再同时指向两个目标；需要“一个 LFO 同时扫音高和滤波”时使用 LFO2 或其他源。最大同时生效的调制路径为 8 条（每个源 1 条）。参数总数 84（2026-12-14 Destination 化后为 78；2026-12-16 EG3 加入 +6）。

### 7.4 调制目标与自然单位（G3、G4）

| 目标选项键 | 自然单位 | 满量程（Depth = ±1） | 施加方式 | 最终钳制 |
| :--- | :--- | :--- | :--- | :--- |
| `GlobalPitch` | 半音 | ±48 st | 加到两个振荡器音高（与 Pitch Bend 相加） | 频率钳制到 [8 Hz, min(20000, 0.45·fs)] |
| `Osc1Pitch` | 半音 | ±48 st | 只加到 OSC1 音高 | 同上 |
| `Osc2Pitch` | 半音 | ±48 st | 只加到 OSC2 音高 | 同上 |
| `Osc1Level` | 百分比百分点 | ±100% | 加到 OSC1 Level 基准（0–100%） | 钳制 0–100% |
| `Osc2Level` | 百分比百分点 | ±100% | 加到 OSC2 Level 基准 | 钳制 0–100% |
| `NoiseLevel` | 百分比百分点 | ±100% | 加到 Noise Level 基准 | 钳制 0–100% |
| `HpfCutoff` | 八度 | ±8 oct | 加到 Cutoff 的 log2 频率（八度） | 20 Hz – min(20000 Hz, 0.45·fs) |
| `HpfResonance` | 百分比百分点 | ±100% | 加到 HPF Resonance 基准 | 钳制 0–100% |
| `LpfCutoff` | 八度 | ±8 oct | 加到 Cutoff 的 log2 频率（八度） | 20 Hz – min(20000 Hz, 0.45·fs) |
| `LpfResonance` | 百分比百分点 | ±100% | 加到 LPF Resonance 基准 | 钳制 0–100% |
| `AmpLevel` | 百分比百分点 | ±100% | 加到 Amp Level 基准，乘在 EG 之后 | 钳制 0–100% |

说明：

- LFO、Keytrack 为双极源（−1..+1），其余源为单极（0..+1）。
- 例：`lfo1.destination = GlobalPitch`、`lfo1.depth` 显示 `+0.5 st`（内部 `depthNorm = 0.5/48`），LFO 在 ±1 摆动时音高在 ±0.5 半音之间变化。
- 例：`modwheel.destination = LpfCutoff`、`modwheel.depth` 显示 `+3.0 oct`，ModWheel 0→1 时 Cutoff 上升 3 个八度。
- 滤波器 Keytrack 专用旋钮独立于调制源：`cutoffOct += (keytrack/100) × (noteNumber − 60)/12`。100% 时截止频率 1:1 跟随音高；与路由中的 `Keytrack` 源可以叠加使用。
- UI 显示 Depth 时按当前 Destination 的单位格式化（`st` / `oct` / `%`）；Destination 为 None 时显示 `—`，控件禁用，内部值保留。
- 包络时间、LFO 参数、Wave、FX 参数都不是调制目标（G4、E5、I5）。

### 7.5 每声部与全局源

- 每声部独立：LFO1、LFO2、EG2、EG3、Velocity、Keytrack 在各自 Voice 内求值，因此 16 个声部可以拥有不同相位和包络进程。
- 全局：ModWheel、Expression 由 `ControllerState` 平滑后广播给所有 Voice；Pitch Bend 也由 `ControllerState` 平滑后加到所有 Voice 的 Global Pitch。
- 在 Mono / Legato 下只有一个 Voice，语义相同；在 Poly 下，全局源的贡献在所有活跃声部中一致。

### 7.6 性能

- 16 声部 × 8 个源 × 48 kHz ≈ 6.1M 次源求值/秒；加上 2 LFO、3 EG、2 振荡器、2 滤波器，现代桌面 CPU 余量很大。
- 所有状态数组在 `prepareToPlay` 预分配，音频线程不分配内存。
- 块首预计算 8 个源的 `dest[i]` 与 `depthScaled[i]`；Destination 为 None 或 Depth 为 0 的源在逐采样循环中跳过。

---

## 8. 全局效果与输出

### 8.1 总线位置与输入输出

```
Σ Voices (mono) ─► FX1 (mono in, stereo out) ─► FX2 (stereo) ─► Master Volume ─► Soft Limiter ─► Stereo Out
```

- FX1、FX2、Master 各只有一份实例，运行在音频线程的全局总线上；不随声部回收而重置（延迟尾音自然延续）。
- 声部求和为单声道，复制到左右声道进入 FX1；FX1 的 Off 模式仅做单声道到立体声的直通复制。

### 8.2 FX1：Off / Chorus / Ensemble / Phaser（H1–H4）

参数：

- 模式：`Off`、`Chorus`、`Ensemble`、`Phaser`；切换模式时进入模式的参数组重置为默认值（H1）；只有当前模式参与处理。
- Chorus：`Rate`、`Depth`、`Mix`。
- Ensemble：`Rate`、`Depth`、`Mix`。
- Phaser：`Rate`、`Depth`、`Center`、`Feedback`、`Mix`。
- 所有参数注册为 APVTS 参数（v1.0 供原生界面与预设使用；后续 VST3 可被宿主自动化）；不参与路由调制（I5）。

实现概要（内部常数在听感调试后固定到 `Fx1Defaults`）：

| 模式 | 结构 | 参数映射初值 |
| :--- | :--- | :--- |
| **Off** | 直通（L = R = 输入） | — |
| **Chorus** | 两路立体声 BBD 风格延迟线：L、R 各一条，LFO 反相（0° / 180°）调制延迟时间；基延迟约 12 ms，Depth 100% 时调制幅度约 ±6 ms；无反馈；干声与湿声按 Mix 线性混合。 | Rate 0.05–10 Hz（默认 0.6 Hz）；Depth 0–100%（默认 50%）；Mix 0–100%（默认 50%，0=全干，100=全湿）。 |
| **Ensemble** | 三路 BBD 合奏：三条调制延迟线，LFO 相位 0° / 120° / 240°，基延迟约 8 / 14 / 20 ms；混合成左右立体声（例如 L = 线1 + 线3，R = 线2 + 线3，再做干湿）；无反馈。 | Rate 0.05–10 Hz（默认 0.7 Hz）；Depth 0–100%（默认 60%）；Mix 0–100%（默认 50%）。 |
| **Phaser** | 6 级一阶全通滤波器级联；LFO 调制全通中心频率（L/R 相位差 90° 产生宽度）；最后一级输出引回输入作为 Feedback（限幅 0–90%，内部再乘安全系数并做软限幅）；干湿按 Mix 混合。全通系数随中心频率逐采样更新：`a = (tan(π f/fs) − 1) / (tan(π f/fs) + 1)`，每级传递 `y = a·x + x₁ − a·y₁`。 | Rate 0.05–10 Hz（默认 0.4 Hz）；Depth 0–100%（默认 70%，映射到 Center 的上下扫频范围，内部约 ±2 oct 满量程）；Center 100–8000 Hz（默认 800 Hz）；Feedback 0–90%（默认 35%）；Mix 0–100%（默认 50%）。 |

- 延迟线读取使用分数延迟插值（线性或三次）；Chorus / Ensemble 的延迟时间被 LFO 连续调制。
- 模式切换时先平滑到新参数默认值，清除或衰减旧模式尾音（Chorus / Ensemble 延迟线保留但不再读取；Phaser 状态清零），避免切换爆音。
- 所有参数变化平滑处理（Rate、Depth、Mix、Center、Feedback）。
- 模式参数重置的同步细节见 4.5。

### 8.3 FX2：Delay（I1–I4）

**参数**

| 参数 | 范围 | 默认 | 说明 |
| :--- | :--- | :--- | :--- |
| Tempo Sync 开关 | Bool | off | off = 毫秒自由时间；on = 拍分同步。 |
| 分频 | Whole / Half / Quarter / Eighth / Sixteenth / ThirtySecond | Eighth | 同步时有效；时间 = `beatsPerCycle × 60 / BPM`，上限 4000 ms。 |
| Time L | 1–4000 ms（对数） | 350 ms | 自由时间模式下的左延迟。 |
| Time R | 1–4000 ms（对数） | 350 ms | Link 关闭时有效；Link 开启时等于 Time L。 |
| Link | Bool | on | on：R 跟随 L；off：L/R 独立。 |
| Feedback | 0–95% | 35% | 上限 95%，不会失控自激。 |
| Mix | 0–100% | 0% | 干湿混合。 |
| Tone | 200–20000 Hz（对数） | 8000 Hz | 反馈回路低通截止频率。 |
| Ping-Pong | Bool | off | 立体声乒乓路由开关。 |

**路由结构**

- 两条独立延迟线（L、R），最大缓冲 4 s。
- 普通模式：
  - `wetL = DelayL(inL + filtered(wetL) * fb)`；`wetR = DelayR(inR + filtered(wetR) * fb)`。
  - 反馈回路中先用 Tone 低通滤波，再乘 `fb`（`fb = feedback/100`，最大 0.95）。
- Ping-Pong 模式：
  - 输入取单声道和 `(inL + inR) / 2` 送入 L 延迟线；
  - 反馈交叉：`wetL` 经 Tone 低通后进入 R 延迟线，`wetR` 经 Tone 低通后进入 L 延迟线；左右交替输出。
  - Mix 混合干声与湿声。
- 延迟读取使用分数延迟插值；Time 参数变化用约 50 ms 平滑，避免咔哒（平滑过程会产生自然的时间滑动）。
- Tempo Sync 开启时，使用 BPM（v1.0 为 `global.bpm`；后续 VST3 优先宿主 BPM）；`timeSec = beatsPerCycle * 60 / BPM`，钳制到 [1 ms, 4000 ms]；L/R 使用同一同步时间（Link 在同步模式下不起作用）。
- FX2 参数不参与路由调制（I5）。

### 8.4 Master Stage（B7）

- 位于 FX2 之后、输出之前。
- `master.volume`：−60 dB 到 +12 dB（默认 0 dB），线性增益平滑约 20 ms；−60 dB 视为静音。
- Soft Limiter：无记忆软限幅保护，透明区阈值 0.9（满幅归一化为 1.0）：

```
softLimit(x):
  a = |x|
  if a <= 0.9: return x
  // 0.9 以上平滑压缩，渐近到 1.0
  return sign(x) * (0.9 + 0.1 * tanh((a - 0.9) / 0.1))
```

- 输出始终钳制在 ±1.0 内；该级用于兜底高共振自激、高反馈反馈与后级电平，不是音色饱和器（尽量保持低电平透明）。

### 8.5 Tempo 来源

- `TempoProvider` 在每个音频块读取播放头：后续 VST3 读取宿主 `AudioPlayHead` 的 `getPosition()`，若 `bpm > 0` 且有效，用宿主 BPM；否则用参数 `global.bpm`（默认 120，范围 40–240）。
- LFO Tempo Sync 与 FX2 Delay Tempo Sync 共用该 BPM 值。
- v1.0 只有 Standalone，没有宿主播放头，固定使用 `global.bpm`；原生界面提供 BPM 控件。

---

## 9. UI 架构与分阶段计划（J1、J5）

### 9.1 原则

- Editor 只通过 APVTS 参数附件与参数 / 预设层交互；不直接访问 `SynthEngine` 或 DSP 对象。
- 所有参数在 `ParameterIDs` / `ParameterSpecs` 中定义一次；UI 控件绑定 ID，不重复定义范围。
- 最终 UI 可整体替换，不影响引擎、参数与预设格式。

### 9.2 阶段

1. **阶段 UI-0（已交付）**：`docs/ui-controls.md` 控件与参数清单，作为 v1.0 原生功能界面与后续 FigCraft 设计稿的共同依据。
2. **阶段 UI-1（归入 v2）**：用 JUCE 内置控件搭出分组面板覆盖 84 个参数。v1.0 实际以预设栏 + JUCE Generic 参数界面交付（M5 验收通过），分组界面待 v2 GUI 重制实现。
   - 建议分组：Global / Preset、OSC1、OSC2、Noise、HPF、LPF、Amp、EG2、LFO1、LFO2、Controllers（Velocity / ModWheel / Expression / Keytrack 的 Destination / Depth）、FX1、FX2、Master。
   - LFO1 / LFO2 / EG2 面板各自带 Destination 与 Modulation 深度控件；FX1 按当前模式显示对应参数组；调制深度按当前 Destination 显示自然单位。
   - Standalone 界面：预设上一个 / 下一个 / 保存 / 加载入口；音频设备设置使用 JUCE Standalone 的标准入口。（屏幕键盘已取消，硬件 MIDI 键盘直连。）
3. **v1.0 功能验收（2026-12-15 通过）**：Standalone 稳定运行，完整音色链、复音 / Mono / Legato、Sustain、调制系统、FX1 / FX2、预设保存加载与硬件 MIDI 演奏全部通过测试和人工试听。界面分区按定版决策归入 v2。
4. **阶段 UI-2（归入 v2 GUI 重制）**：在 FigCraft 完成设计稿与交互原型，核对控件分组、尺寸、状态（模式切换、路由单位变化）。
5. **阶段 UI-3（归入 v2 GUI 重制）**：在 JUCE 中自绘控件与 LookAndFeel，实现现代、干净、可缩放的界面；不追求示波器、频谱等可视化（J5 的“可缩放”归入此阶段）。重绘不影响引擎、参数与预设格式。

### 9.3 MIDI 输入（2026-12-15 变更）

- 屏幕键盘已取消：用户直接连接硬件 MIDI 键盘，Standalone 的 MIDI 设备输入由 JUCE Standalone 外壳汇入 `processBlock` 的 `MidiBuffer`。
- 处理器解析同一 `MidiBuffer`（Note On / Off、CC1 / CC11 / CC64 / CC120 / CC123、Pitch Bend），与后续 VST3 宿主 MIDI 共用一条路径。

### 9.4 预设与界面控件

- 顶部预设区：预设名称、上一个、下一个、保存、加载（文件对话框）。
- 所有 UI 参数控件直接挂 APVTS 附件，由 APVTS 通知与预设加载同步刷新（后续 VST3 宿主自动化同样生效）。
- FX1 模式切换时，UI 需要刷新该模式参数控件为新默认值（由 APVTS 通知自动完成）。
- 调制源面板：LFO1 / LFO2 / EG2 与 Controllers 的每个源各有 Destination 选择器（item box / 下拉）与 Modulation 深度控件；切换 Destination 时 Depth 的显示单位随之变化，Destination 为 None 时 Depth 禁用并显示 `—`。

---

## 10. 构建、测试与验证（J6）

### 10.1 单元测试（确定性，无音频设备）

使用 JUCE UnitTest 控制台运行器（零第三方测试库）；`subnext_dsp` 层的测试不依赖 JUCE 也可单独编译。

| 测试文件 | 覆盖点 |
| :--- | :--- |
| `OscillatorTests` | 5 档波形输出范围；频率 / 周期精度；Note On 相位重置；PolyBLEP 对锯齿 / 脉冲的修正（与 naive 对比高频混叠能量下降）；无 NaN / Inf；极端音高钳制。 |
| `NoiseTests` | White / Pink 输出在范围内、无直流；不同声部种子不同；切换 White/Pink 状态行为；Peak / RMS 合理。 |
| `FilterTests` | HPF / LPF 幅频响应（多个 Cutoff、Resonance、采样率）；Keytrack 100% 的八度跟随；快速调制稳定；Res 100 自激有界且输出有限；无 Drive。 |
| `EnvelopeTests` | Attack 线性；Decay / Release 指数（90% 时长语义、末端吸附）；Reset vs Legato 重触发；Release 中再次触发；采样率无关。 |
| `LfoTests` | 三种波形值；自由 Hz 与 6 档同步频率（给定 BPM）；Key Sync 开 / 关的相位；每声部独立。 |
| `ModulationTests` | 8 个源各自仅有一个 Destination 与 Depth；11 个目标的满量程换算；多源指向同一目标时相加与钳制；Destination 为 None / Depth 为 0 跳过；逐采样求值；无 Via / 乘法；Keytrack 源公式；全局源共享；切换 Destination 不改变 Depth 归一化值。 |
| `VoiceManagerTests` | Poly 16 声部分配；窃音优先级（先 Release 再最老）；3 ms 淡出；同音复音；Mono Last-Note 栈；Legato 不重触发；Sustain 延迟释放；All Notes Off。 |
| `EffectsTests` | FX1 四模式输出有限、Off 直通、模式切换参数重置默认值；Chorus / Ensemble 调制延迟；Phaser 6 级全通与反馈限幅；Delay 左右时间、Link、Ping-Pong、Feedback 封顶、Tone 低通、Tempo Sync 时间换算。 |
| `SerializationTests` | 84 个参数 JSON 往返一致；缺失填默认、未知忽略、非法回退；版本迁移入口；处理器状态与预设结构；预设文件保存 / 读取。 |
| `ParameterLayoutTests` | 参数 ID 唯一；数量 84；选项键与 `ParameterSpecs` 一致；全部注册为可自动化的 APVTS 参数（v1.0 在 Standalone 内验证参数读写，后续 VST3 暴露给宿主）；范围 / 默认值匹配 `ui-controls.md`。 |

### 10.2 无 GUI 离线渲染测试

`subnext_render`（命令行工具）：

- 不创建音频设备、不打开窗口；直接构造 `EngineParams` / 预设 + MIDI 事件表，按 48 kHz 渲染到内存 / WAV 文件。
- 内置用例：
  1. Init 预设 + 单音 C3：输出有限、峰值在合理范围、频谱主频正确。
  2. 多声部 16 音同时发声：无削波（软限幅后 ≤ 1.0）、无 NaN。
  3. 调制路由用例：各目标施加 LFO / EG2 后输出与基线不同且确定。
  4. FX1 各模式与 FX2 Ping-Pong 用例：立体声差异存在、左右延迟交替符合预期。
  5. 一致性：同一输入两次渲染逐采样一致（固定噪声种子）；开启噪声时用固定种子注入。
  6. 性能基线：16 声部满载渲染 10 秒的耗时统计（不设硬门槛，仅记录）。
- 输出 `render_report.json`（时长、峰值、RMS、是否有 NaN、校验哈希），供快速回归。

### 10.3 验证顺序

1. 每完成一个模块运行对应单元测试。
2. 每完成一个里程碑运行全部单元测试 + `subnext_render`。
3. v1.0（阶段 UI-1 完成后）只用 Standalone 实际试听，验证预设切换、硬件 MIDI 输入、延音、音色链与 FX；VST3 宿主自动化与 DAW 验证推迟到 v1.0 功能验收通过之后。
4. 可选（v1.0 之后引入 VST3 时）：用插件验证工具（如 pluginval 或宿主自带校验）做基础合规检查（开发工具，不是运行时依赖）。

---

## 11. 音频线程与实时安全

- **线程划分**
  - 消息线程：UI、预设文件 IO、JSON 解析、`AsyncUpdater` 同步 FX1 默认值。
  - 音频线程：`processBlock` 中只做数值计算、MIDI 解析与缓冲写入。
  - 宿主自动化线程（后续 VST3）：通过 APVTS 原子参数写入，由音频线程块首读取；v1.0 中 UI 写入同样走 APVTS 原子值。
- **禁止项（音频线程）**：`new/delete`、`std::vector` 扩容、互斥锁、文件读写、日志、异常抛出、`juce::String` 频繁构造。
- **预分配**：所有 Voice、延迟线、临时缓冲、路由数组在 `prepareToPlay` 中按最大块长与采样率分配；`processBlock` 不再分配。
- **参数同步**：APVTS 原子值；引擎通过 `EngineParams` 快照读取；平滑器逐采样过渡。离散参数切换在块边界应用。
- **UI → 引擎的命令**（如清空声部、All Notes Off、预设切换）走无锁原子标志 / 无锁队列或 `AsyncUpdater`，不在音频线程加锁。
- **Denormal**：`processBlock` 入口使用 `juce::ScopedNoDenormals`（或等效 FTZ/DAZ 处理）；滤波器、延迟线内部对极小值做 flush。
- **状态重置**：`prepareToPlay` 重置所有 DSP 状态并保留参数；`releaseResources` 不释放参数；采样率或块长变化时重新计算平滑与延迟线长度。
- **输出保护**：Master 软限幅最后一级兜底；任何 Voice 状态异常都不影响其他声部（逐声部独立状态）。

---

## 12. 建议实施顺序

| 里程碑 | 内容 | 退出条件 |
| :--- | :--- | :--- |
| **M0 工作区与骨架** | 初始化 CMake / JUCE 7.0.15-security 工程；`subnext_dsp`、`subnext_engine`、`subnext_params`、`SubNext` Standalone 目标（`FORMATS Standalone`）、`subnext_tests`、`subnext_render` 空壳；参数 ID / 规格表草案。 | CMake 配置成功；Standalone 能加载空插件；测试运行器可运行。 |
| **M1 基础发声** | Oscillator（5 波形 + PolyBLEP）、Noise（White/Pink）、Mixer ×1/3、Amp EG（v1.0 时为线性 ADSR；v1.2 起改指数）、VCA（Velocity / Amp Level）、基础 Poly 16 声部；`EngineParams` 直驱测试。 | 单音 / 和弦可听；振荡器 / 噪声 / 包络 / 参数测试通过；离线渲染用例 1 通过。 |
| **M2 滤波与声部管理** | HPF / LPF ZDF-SVF（Res、自激、Keytrack）；Poly / Mono / Legato；Sustain；窃音；Pitch Bend；控制器平滑。 | 滤波测试、VoiceManager 测试通过；4 种模式试听正常。 |
| **M3 调制系统** | LFO1 / LFO2（三波形、同步、Key Sync）；EG2；Destination 模式（每源 1 目标 + 1 深度）→ 11 个目标；逐采样求值；自然单位显示。 | Modulation / LFO 测试通过；调制路由离线渲染用例通过。 |
| **M4 全局效果与输出** | FX1（Off / Chorus / Ensemble / Phaser + 模式切换重置）；FX2 Delay（Link / Ping-Pong / Tone / Sync / 反馈封顶）；Master Volume + Soft Limiter。 | Effects 测试通过；立体声输出与尾音正常；离线渲染用例 4 通过。 |
| **M5 预设、参数与 Standalone** | 78 参数 APVTS 布局（v1.2 起 84）；JSON 状态与预设；上一个 / 下一个；Standalone MIDI 直连（屏幕键盘取消）。 | 参数布局 / 序列化测试通过；Standalone 预设保存加载、上一 / 下一、硬件 MIDI 演奏正常。宿主自动化验证归入 v1.0 之后的 VST3 阶段。 |
| **M6 界面（归入 v2 GUI 重制）** | 原分组界面 / FigCraft 设计稿 / 最终自绘 UI 不在 v1.0 推进（2026-12-15 定版）；v1.0 以预设栏 + Generic 参数界面通过功能验收。 | v2 启动时：控件清单全覆盖；UI 流程、模式切换与数值显示符合设计稿；回归测试全部通过。 |

---

## 13. 待确认与风险

1. **许可与 JUCE 版本（2026-12-15 已确认）**：项目按 GPLv3 发布，使用 GPLv3 开源路径的 **JUCE 7.0.15-security**（双许可 GPLv3 / 商业，本项目走 GPLv3）；不使用 MinSynth 现有的 JUCE 9.0.5（AGPLv3）。注意 JUCE 7 已停止功能更新，`7.0.15-security` 是 GPLv3 分支的安全补丁版；后续如需升级到 JUCE 8 / 9，必须重新评估 AGPLv3 许可与迁移成本，不能在未确认前混用。
2. **听感常数**：Chorus / Ensemble 的基延迟、调制深度、Ensemble 混合方式，Phaser 的扫频范围与反馈安全系数，SVF 自激限幅与增益补偿系数，粉噪声归一化系数，Soft Limiter 拐点，均为初值，需在听感调试与测试后固定并写回文档。
3. **默认值**：`docs/ui-controls.md` 中的默认值（Init 音色：OSC1 Saw 100%、OSC2 0%、Noise 0%、LPF 12 kHz、FX1 Off、FX2 Mix 0% 等）是工程起点，可在不改变架构的前提下调整。
4. **Delay Tempo Sync 分频**：I2 未单独列出分频档位，当前与 LFO 共用 6 档直分；若后续需要附点 / 三连音，扩展 `division` 选项即可（参数枚举与 JSON 迁移需同步）。
5. **Amp EG 重触发与 Mono / Legato 的组合**：`voice.mode` 控制单音 / 连奏的音符分配；`amp.env_trigger` 控制触发时包络从 0 还是从当前电平开始。Legato 重叠按键在 `Legato` 模式下不触发；若后续觉得参数语义重叠，可合并为一个选项（当前保留两项，均注册为 APVTS 参数，后续 VST3 暴露给宿主自动化）。
6. **UI 设计与可缩放（v1.0 之后）**：v1.0 只交付原生功能界面，最终 UI 等 v1.0 功能验收通过后再按 FigCraft 设计稿与交互原型推进；控件清单是当前参数层的完整集合，若设计稿增删控件，需要回到 `ParameterSpecs`、`ui-controls.md` 同步修改。
7. **宿主兼容性与 VST3（v1.0 之后）**：v1.0 只交付 Standalone，不验证 DAW 宿主；后续加入 VST3（Windows x64）时，至少在 2 个主流宿主 + Standalone 验证参数自动化、MIDI、状态保存。
8. **Destination 模式的取舍（2026-12-14 变更）**：每个调制源只能发往一个目标，最多 7 条调制路径同时生效；同一目标仍可被多个源叠加。无法让同一个 LFO 同时调制 OSC1 Pitch 与 LPF Cutoff，需要时使用另一个源，或以后把 Destination 扩展为多目标列表（参数与 UI 需同步扩展）。这是有意的简化，不属于缺陷。
9. **v1.0 范围（2026-12-15 定版）**：v1.0 是试水版，交付 Standalone（硬件 MIDI 直连）+ 预设栏 + Generic 参数界面；M5 功能验收已通过。VST3、界面分区、FigCraft 设计稿 / 交互原型与最终自绘 UI 全部归入 v2 GUI 重制。
