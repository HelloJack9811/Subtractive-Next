#pragma once
// DSP 层公共类型：波形 / 噪声 / 包络触发 / LFO 形状 / 同步分档。
// 引擎层（engine/EngineTypes.h）以 using 别名复用，保持单一来源。

namespace subnext::dsp {

// 振荡器波形（C1 / C2）：5 档离散。
enum class OscWaveform { Sine, Triangle, Pulse50, Pulse25, Saw };

// 噪声类型（C7）。
enum class NoiseType { White, Pink };

// 包络重触发模式（E3）：Reset 从 0 起音；Legato 从当前电平继续。
enum class EnvTrigger { Reset, Legato };

// LFO 波形（F1）。
enum class LfoShape { Sine, Triangle, Square };

// LFO / Delay 共用的 6 档直分同步（F2 补充、I2）。
enum class SyncDivision { Whole, Half, Quarter, Eighth, Sixteenth, ThirtySecond };
constexpr int kNumSyncDivisions = 6;

// 分档对应的每周期拍数（whole=4 拍 ... 32nd=0.125 拍）。
float lfoBeatsPerCycle(SyncDivision division);

// 同步模式下的 LFO 频率（Hz）。
float lfoSyncedFreq(SyncDivision division, float bpm);

} // namespace subnext::dsp
