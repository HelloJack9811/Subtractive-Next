# SubNext 控件与参数清单

> 用途：v1.0 原生功能界面（UI-1）的依据；后续 FigCraft 设计稿 / 交互原型与 `ParameterSpecs`、测试也以本清单为对照表。
> 参数总数：**84 个 APVTS 参数**（v1.2 起含 EG3）。v1.0 只交付 Standalone，参数在 Standalone 内通过原生界面控制并随预设保存；后续加入 VST3 时全部暴露为宿主自动化参数。
> 调制路由：Destination 模式——每个调制源只有一个 Destination 与一个 Modulation 深度（见第 8 节）。
> 归档：`docs/architecture.md` 第 4、6、7、8 节。

---

## 1. 全局与预设

### 1.1 非参数控件（不进 APVTS）

| 控件 | 类型 | 说明 |
| :--- | :--- | :--- |
| 预设名称 | 文本显示 | 当前预设名（未保存时显示文件名或 `Init`） |
| 上一个预设 / 下一个预设 | 按钮 | 在用户预设目录（默认 `Documents\SubNext\Presets`）内按文件名排序循环切换；无预设时禁用 |
| 保存预设 / 另存为 | 按钮 | 写 `.subnext`（UTF-8 JSON）；不含工厂库 |
| 加载预设 | 按钮 | 打开文件对话框导入 `.subnext`；v1.0 的 Standalone 状态由处理器 JSON 保存，后续 VST3 的宿主状态由 DAW 管理 |
| ~~屏幕键盘~~ | — | 2026-12-15 取消：用户直接连接硬件 MIDI 键盘，Standalone MIDI 设备输入统一进 MIDI 路径 |

### 1.2 全局参数

| 参数 ID | 界面标签 | 类型 | 范围 / 选项 | 默认 | 单位 | 备注 |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| `voice.mode` | Voice Mode | 选项 | `Poly` / `Mono` / `Legato` | `Poly` | — | Mono 重触发；Legato 重叠按键不重触发 |
| `pitchbend.range` | Pitch Bend Range | 浮点 | 0–12，步进 1 | 2 | 半音 | 弯音轮硬连线到 Global Pitch |
| `global.bpm` | Tempo | 浮点 | 40–240 | 120 | BPM | 无宿主 BPM 时使用（Standalone 必用） |
| `master.volume` | Master Volume | 浮点 | −60 – +12 | 0 | dB | FX2 之后；其后固定软限幅 |

---

## 2. 振荡器

### 2.1 OSC 1

| 参数 ID | 界面标签 | 类型 | 范围 / 选项 | 默认 | 单位 | 备注 |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| `osc1.wave` | Waveform | 选项 | `Sine` / `Triangle` / `Pulse50` / `Pulse25` / `Saw` | `Saw` | — | 5 档离散；切换立即生效 |
| `osc1.octave` | Octave | 整数 | −4 – +4 | 0 | oct | |
| `osc1.semi` | Semi | 整数 | −12 – +12 | 0 | st | |
| `osc1.fine` | Fine | 浮点 | −100 – +100 | 0 | cents | |
| `osc1.level` | Level | 浮点 | 0–100 | 100 | % | 可被调制目标 Osc1Level；混合后整体 ×1/3 |

### 2.2 OSC 2

| 参数 ID | 界面标签 | 类型 | 范围 / 选项 | 默认 | 单位 | 备注 |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| `osc2.wave` | Waveform | 选项 | `Sine` / `Triangle` / `Pulse50` / `Pulse25` / `Saw` | `Saw` | — | |
| `osc2.octave` | Octave | 整数 | −4 – +4 | 0 | oct | |
| `osc2.semi` | Semi | 整数 | −12 – +12 | 0 | st | |
| `osc2.fine` | Fine | 浮点 | −100 – +100 | 0 | cents | |
| `osc2.level` | Level | 浮点 | 0–100 | 0 | % | 可被调制目标 Osc2Level |

---

## 3. 噪声

| 参数 ID | 界面标签 | 类型 | 范围 / 选项 | 默认 | 单位 | 备注 |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| `noise.type` | Noise Type | 选项 | `White` / `Pink` | `White` | — | 离散切换 |
| `noise.level` | Noise Level | 浮点 | 0–100 | 0 | % | 可被调制目标 NoiseLevel |

---

## 4. 滤波器（无 Drive）

### 4.1 HPF

| 参数 ID | 界面标签 | 类型 | 范围 | 默认 | 单位 | 备注 |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| `hpf.cutoff` | Cutoff | 浮点（对数） | 20–20000 | 20 | Hz | 可被调制目标 HpfCutoff（八度） |
| `hpf.resonance` | Resonance | 浮点 | 0–100 | 0 | % | 100% 可自激；可被调制目标 HpfResonance |
| `hpf.keytrack` | Keytrack | 浮点 | 0–100 | 0 | % | 100% = Cutoff 随音高 1:1 移动；独立于调制源 |

### 4.2 LPF

| 参数 ID | 界面标签 | 类型 | 范围 | 默认 | 单位 | 备注 |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| `lpf.cutoff` | Cutoff | 浮点（对数） | 20–20000 | 12000 | Hz | 可被调制目标 LpfCutoff（八度） |
| `lpf.resonance` | Resonance | 浮点 | 0–100 | 0 | % | 100% 可自激；可被调制目标 LpfResonance |
| `lpf.keytrack` | Keytrack | 浮点 | 0–100 | 0 | % | 100% = Cutoff 随音高 1:1 移动；独立于调制源 |

---

## 5. 包络与 Amp

### 5.1 Amp（固定用于 VCA）

| 参数 ID | 界面标签 | 类型 | 范围 | 默认 | 单位 | 备注 |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| `amp.attack` | Attack | 浮点（对数） | 1–10000 | 5 | ms | 线性上升 |
| `amp.decay` | Decay | 浮点（对数） | 1–10000 | 200 | ms | 指数衰减（90% 时长语义） |
| `amp.sustain` | Sustain | 浮点 | 0–100 | 100 | % | |
| `amp.release` | Release | 浮点（对数） | 1–10000 | 100 | ms | |
| `amp.velocity` | Velocity Sensitivity | 浮点 | 0–100 | 50 | % | 硬连 VCA：`gain = (1−s) + s·velocity`；不是路由 |
| `amp.level` | Amp Level | 浮点 | 0–100 | 100 | % | 可被调制目标 AmpLevel（乘在 EG 之后） |
| `amp.env_trigger` | Env Retrigger | 选项 | `Reset` / `Legato` | `Reset` | — | Reset 从 0 起音；Legato 从当前电平继续 |

### 5.2 EG2（自由调制源）

| 参数 ID | 界面标签 | 类型 | 范围 / 选项 | 默认 | 单位 | 备注 |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| `eg2.attack` | Attack | 浮点（对数） | 1–10000 | 5 | ms | 指数 ADSR（Attack 线性）；0–1 单极输出 |
| `eg2.decay` | Decay | 浮点（对数） | 1–10000 | 300 | ms | |
| `eg2.sustain` | Sustain | 浮点 | 0–100 | 100 | % | |
| `eg2.release` | Release | 浮点（对数） | 1–10000 | 100 | ms | |
| `eg2.destination` | Destination | 选项 | `None` + 11 个目标（见 8.1） | `None` | — | EG2 唯一的调制目标 |
| `eg2.depth` | Modulation | 浮点 | −1.0 – +1.0（归一化，显示自然单位） | 0 | 随 Destination | 负值反相；Destination 为 None 时禁用并显示 `—` |

---

### 5.3 EG3（自由调制源，v1.2 新增）

| 参数 ID | 界面标签 | 类型 | 范围 / 选项 | 默认 | 单位 | 备注 |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| `eg3.attack` | Attack | 浮点（对数） | 1–10000 | 5 | ms | 与 EG2 同规格；指数曲线 |
| `eg3.decay` | Decay | 浮点（对数） | 1–10000 | 300 | ms | 90% 时长语义 |
| `eg3.sustain` | Sustain | 浮点 | 0–100 | 100 | % | |
| `eg3.release` | Release | 浮点（对数） | 1–10000 | 100 | ms | 90% 时长语义 |
| `eg3.destination` | Destination | 选项 | `None` + 11 个目标（见 8.1） | `None` | — | EG3 唯一的调制目标 |
| `eg3.depth` | Modulation | 浮点 | −1.0 – +1.0（归一化，显示自然单位） | 0 | 随 Destination | 负值反相；Destination 为 None 时禁用并显示 `—` |

---

## 6. LFO 1 / LFO 2（含 Destination / Modulation）

两个 LFO 参数相同，ID 前缀分别为 `lfo1.` 与 `lfo2.`。

| 参数 ID | 界面标签 | 类型 | 范围 / 选项 | 默认 | 单位 | 备注 |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| `lfo1.shape` | Shape | 选项 | `Sine` / `Triangle` / `Square` | `Sine` | — | 双极 −1..+1 |
| `lfo1.rate` | Rate | 浮点（对数） | 0.01–50 | 5 | Hz | `sync = false` 时生效 |
| `lfo1.sync` | Tempo Sync | 布尔 | off / on | off | — | 开：使用分频，v1.0 按 `global.bpm`；后续 VST3 优先宿主 BPM |
| `lfo1.division` | Division | 选项 | `Whole` / `Half` / `Quarter` / `Eighth` / `Sixteenth` / `ThirtySecond`（显示 `1/1`…`1/32`） | `Quarter` | — | `sync = true` 时生效 |
| `lfo1.key_sync` | Key Sync | 布尔 | off / on | on | — | Note On 重置该声部 LFO 相位为 0 |
| `lfo1.destination` | Destination | 选项 | `None` + 11 个目标（见 8.1） | `None` | — | LFO1 唯一的调制目标 |
| `lfo1.depth` | Modulation | 浮点 | −1.0 – +1.0（归一化，显示自然单位） | 0 | 随 Destination | 负值反相；Destination 为 None 时禁用并显示 `—` |

`lfo2.shape`、`lfo2.rate`、`lfo2.sync`、`lfo2.division`、`lfo2.key_sync`、`lfo2.destination`、`lfo2.depth` 同上，默认值相同。

> UI 提示：`sync` 打开时显示 Division 控件并隐藏 / 禁用 Rate；关闭时相反。两者都保留在 APVTS 参数中。Destination 使用 item box / 下拉，位置在 LFO 分区内；Modulation 深度旋钮紧随其后。

---

## 7. Controllers 调制源（Velocity / ModWheel / Expression / Keytrack）

这四个源各有一对 Destination / Depth 参数，放在 Controllers 区域（每源一行或一张小卡）。Velocity 的内置 VCA 灵敏度 `amp.velocity` 仍在 Amp 分区，与此处的自由调制目的地互不替代。

| 调制源 | Destination 参数 | Depth 参数 | 源值 | 归属 | 备注 |
| :--- | :--- | :--- | :--- | :--- | :--- |
| Velocity | `velocity.destination` | `velocity.depth` | 0..1，Note On 锁存 | 每声部 | 默认 `None` / 0 |
| ModWheel | `modwheel.destination` | `modwheel.depth` | 0..1（CC1 / 127） | 全局，平滑 | 默认 `None` / 0 |
| Expression | `expression.destination` | `expression.depth` | 0..1（CC11 / 127） | 全局，平滑 | 默认 `None` / 0 |
| Keytrack | `keytrack.destination` | `keytrack.depth` | `clamp((note − 60) / 48, −1, +1)` | 每声部 | 默认 `None` / 0；与滤波器 Keytrack 旋钮并存 |

四个 `destination` 均为选项（`None` + 11 个目标，默认 `None`）；四个 `depth` 均为浮点 −1.0 – +1.0（归一化，默认 0，显示当前 Destination 的自然单位，负值反相）。控件规则与 LFO / EG2 的 Destination / Depth 相同。

---

## 8. Destination 与 Depth 规则

### 8.1 Destination 选项（`None` + 11 个目标）

`None`、`GlobalPitch`、`Osc1Pitch`、`Osc2Pitch`、`Osc1Level`、`Osc2Level`、`NoiseLevel`、`HpfCutoff`、`HpfResonance`、`LpfCutoff`、`LpfResonance`、`AmpLevel`。

### 8.2 Depth 显示换算

| Destination | 显示单位 | 满量程（归一化 Depth = ±1） | 显示示例 |
| :--- | :--- | :--- | :--- |
| `GlobalPitch` / `Osc1Pitch` / `Osc2Pitch` | 半音 `st` | ±48 st | 归一化 `+0.25` → `+12.0 st` |
| `HpfCutoff` / `LpfCutoff` | 八度 `oct` | ±8 oct | 归一化 `−0.5` → `−4.0 oct` |
| `Osc1Level` / `Osc2Level` / `NoiseLevel` | 百分比 `%` | ±100% | 归一化 `+0.5` → `+50%` |
| `HpfResonance` / `LpfResonance` | 百分比 `%` | ±100% | 归一化 `+0.3` → `+30%` |
| `AmpLevel` | 百分比 `%` | ±100% | 归一化 `−0.2` → `−20%` |
| `None` | — | — | 显示 `—`，Depth 控件禁用 |

### 8.3 行为约定

- **单源单目标**：每个源只有一个 Destination；7 个源最多同时产生 7 条调制路径。
- **多源同目标**：允许；各源贡献相加后按目标钳制（例如 EG2 → LpfCutoff 与 LFO1 → LpfCutoff 同时生效时叠加）。
- **纯加法**：无 Via / 乘法；最终调制 = `sourceValue × depth × targetFullScale` 后累加。
- **单位切换**：改变 Destination 时，Depth 的归一化值保留，显示单位与数值随新目标换算；Destination 为 `None` 时内部值保留、控件禁用并显示 `—`。
- **Init 状态**：7 个源全部为 `Destination = None`、`Depth = 0`。
- **APVTS 参数**：14 个 Destination / Depth 参数全部注册到 APVTS（v1.0 供 Standalone 原生界面与预设使用；后续 VST3 可被宿主自动化，其中 Destination 自动化会即时切换目标，Depth 连续平滑）。

---

## 9. FX1（Off / Chorus / Ensemble / Phaser）

| 参数 ID | 界面标签 | 类型 | 范围 / 选项 | 默认 | 单位 | 备注 |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| `fx1.mode` | Mode | 选项 | `Off` / `Chorus` / `Ensemble` / `Phaser` | `Off` | — | 切换模式时，进入的模式参数重置为默认值 |

### 9.1 Chorus 参数组（仅 `fx1.mode = Chorus` 显示）

| 参数 ID | 界面标签 | 类型 | 范围 | 默认 | 单位 |
| :--- | :--- | :--- | :--- | :--- | :--- |
| `fx1.chorus.rate` | Rate | 浮点（对数） | 0.05–10 | 0.6 | Hz |
| `fx1.chorus.depth` | Depth | 浮点 | 0–100 | 50 | % |
| `fx1.chorus.mix` | Mix | 浮点 | 0–100 | 50 | % |

### 9.2 Ensemble 参数组（仅 `fx1.mode = Ensemble` 显示）

| 参数 ID | 界面标签 | 类型 | 范围 | 默认 | 单位 |
| :--- | :--- | :--- | :--- | :--- | :--- |
| `fx1.ensemble.rate` | Rate | 浮点（对数） | 0.05–10 | 0.7 | Hz |
| `fx1.ensemble.depth` | Depth | 浮点 | 0–100 | 60 | % |
| `fx1.ensemble.mix` | Mix | 浮点 | 0–100 | 50 | % |

### 9.3 Phaser 参数组（仅 `fx1.mode = Phaser` 显示）

| 参数 ID | 界面标签 | 类型 | 范围 | 默认 | 单位 |
| :--- | :--- | :--- | :--- | :--- | :--- |
| `fx1.phaser.rate` | Rate | 浮点（对数） | 0.05–10 | 0.4 | Hz |
| `fx1.phaser.depth` | Depth | 浮点 | 0–100 | 70 | % |
| `fx1.phaser.center` | Center | 浮点（对数） | 100–8000 | 800 | Hz |
| `fx1.phaser.feedback` | Feedback | 浮点 | 0–90 | 35 | % |
| `fx1.phaser.mix` | Mix | 浮点 | 0–100 | 50 | % |

> UI 提示：FX1 面板只有一个模式选择器 + 当前模式的参数组（共 3 / 3 / 5 个旋钮）。切换模式后，新模式的参数值回到上表默认值，需要刷新控件显示。

---

## 10. FX2（Delay）

| 参数 ID | 界面标签 | 类型 | 范围 / 选项 | 默认 | 单位 | 备注 |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| `fx2.sync` | Tempo Sync | 布尔 | off / on | off | — | 开：使用分频 |
| `fx2.division` | Division | 选项 | `Whole` / `Half` / `Quarter` / `Eighth` / `Sixteenth` / `ThirtySecond` | `Eighth` | — | `sync = true` 时生效 |
| `fx2.time_l` | Time L | 浮点（对数） | 1–4000 | 350 | ms | `sync = false` 时生效 |
| `fx2.time_r` | Time R | 浮点（对数） | 1–4000 | 350 | ms | `sync = false` 且 `link = false` 时生效 |
| `fx2.link` | Link L/R | 布尔 | off / on | on | — | 开：Time R 跟随 Time L |
| `fx2.feedback` | Feedback | 浮点 | 0–95 | 35 | % | 硬上限 95% |
| `fx2.mix` | Mix | 浮点 | 0–100 | 0 | % | 干湿混合 |
| `fx2.tone` | Tone | 浮点（对数） | 200–20000 | 8000 | Hz | 反馈回路低通截止 |
| `fx2.pingpong` | Ping-Pong | 布尔 | off / on | off | — | 立体声乒乓 |

> UI 提示：`sync` 开时显示 Division 并禁用 Time L/R；`link` 打开时禁用 Time R。所有参数始终保留在 APVTS 中。

---

## 11. 建议面板分组（v1.0 原生 UI-1；后续 FigCraft 参考）

| 分组 | 包含参数 | 面板数量 / 备注 |
| :--- | :--- | :--- |
| Global / Preset | 预设栏、`voice.mode`、`pitchbend.range`、`global.bpm`、`master.volume` | 顶部栏 |
| OSC 1 | `osc1.*` | 5 个控件 |
| OSC 2 | `osc2.*` | 5 个控件 |
| Noise | `noise.*` | 2 个控件 |
| HPF | `hpf.*` | 3 个控件 |
| LPF | `lpf.*` | 3 个控件 |
| Amp | `amp.attack/decay/sustain/release/velocity/level/env_trigger` | 7 个控件（不含自由调制目标） |
| EG2 | `eg2.attack/decay/sustain/release` + `eg2.destination` + `eg2.depth` | 6 个控件 |
| EG3 | `eg3.attack/decay/sustain/release` + `eg3.destination` + `eg3.depth` | 6 个控件 |
| LFO 1 | `lfo1.shape/rate/sync/division/key_sync` + `lfo1.destination` + `lfo1.depth` | 7 个控件 |
| LFO 2 | `lfo2.shape/rate/sync/division/key_sync` + `lfo2.destination` + `lfo2.depth` | 7 个控件 |
| Controllers | Velocity / ModWheel / Expression / Keytrack 各一组 Destination + Modulation | 8 个控件（4 × 2） |
| FX1 | `fx1.mode` + 当前模式参数组 | 1 个模式选择器 + 3 / 3 / 5 个旋钮 |
| FX2 | `fx2.*` | 9 个控件（含条件显示） |
| Master | `master.volume`（已计入 Global） | — |
| Keyboard | （已取消：硬件 MIDI 键盘直连） | — |

### 11.1 交互状态清单（给设计稿用）

- **旋钮 / 滑杆**：正常、悬停、聚焦（键盘）、拖动中、禁用（被 `sync` / `link` / Destination = None 等条件禁用时）。
- **选项 / 下拉**：折叠、展开、选中；FX1 模式切换后的参数刷新。
- **调制源 Destination（item box / 下拉）**：未设置（`None`）、已设置（显示目标名）；与 Modulation 深度旋钮并排放在源分区内。切换目标时 Depth 的显示单位（`st` / `oct` / `%`）与数值随之变化。
- **调制深度（Modulation）**：双极旋钮 / 滑杆，中心 0；正负方向；Destination = None 时禁用并显示 `—`。
- **布尔开关**：开 / 关；LFO Key Sync、FX2 Link、Ping-Pong、Tempo Sync。
- **按钮**：预设上一个 / 下一个（到边界循环）、保存 / 加载。
- **数值显示**：带单位；百分比、Hz、ms、dB、半音 `st`、八度 `oct`；小数位数统一，等宽数字（`tnum`）。
- **整体**：v1.0 原生功能界面不追求最终视觉；最终 UI（现代、干净、可缩放，不含示波器 / 频谱等可视化）在 v1.0 功能验收通过后按 FigCraft 设计稿确定。

---

## 12. 参数统计（与测试对照）

| 分组 | 参数数量 |
| :--- | :--- |
| 全局 | 4 |
| OSC 1 | 5 |
| OSC 2 | 5 |
| Noise | 2 |
| HPF | 3 |
| LPF | 3 |
| Amp | 7 |
| EG2（4 + Destination/Depth） | 6 |
| EG3（4 + Destination/Depth，v1.2） | 6 |
| LFO 1（5 + Destination/Depth） | 7 |
| LFO 2（5 + Destination/Depth） | 7 |
| Controllers（4 源 × Destination/Depth） | 8 |
| FX1 | 12 |
| FX2 | 9 |
| **合计** | **84** |

`ParameterLayoutTests` 应断言：参数总数 84、ID 唯一、全部注册为可自动化的 APVTS 参数（v1.0 在 Standalone 内验证；后续 VST3 暴露给宿主）、每个参数的选项键与范围与本清单一致。
