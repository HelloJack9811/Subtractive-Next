#pragma once
// 引擎层公共类型与稳定选项键。
// 数值类枚举（波形 / 噪声 / 包络触发 / LFO 形状 / 同步分档）定义在 dsp/DspTypes.h，
// 这里以别名复用，保持单一来源。
// 选项键是 JSON 预设与 UI 显示的命名来源（与 docs/ui-controls.md 一致），
// 参数层与序列化都从这里取键，不得散落字符串字面量。

#include "dsp/DspTypes.h"

namespace subnext::engine {

using subnext::dsp::EnvTrigger;
using subnext::dsp::LfoShape;
using subnext::dsp::NoiseType;
using subnext::dsp::OscWaveform;
using subnext::dsp::SyncDivision;
using subnext::dsp::kNumSyncDivisions;

constexpr int kNumVoices = 16;

// 发声模式（B2）：Poly 复音；Mono 单音重触发；Legato 单音连奏不重触发。
enum class VoiceMode { Poly, Mono, Legato };

// FX1 模式（H1）：四选一，切换时该模式参数重置为默认值。
enum class Fx1Mode { Off, Chorus, Ensemble, Phaser };

// 调制源（7.1）：Destination 模式下每源 1 个 Destination + 1 个 Depth。
// v1.2：新增 Eg3（自由包络源，与 Eg2 同规格）。
enum class ModSource { Lfo1, Lfo2, Eg2, Eg3, Velocity, ModWheel, Expression, Keytrack };
constexpr int kNumModSources = 8;

// 调制目标（7.4）：None + 11 个目标；Destination 模式下每个源单选其一。
enum class ModDestination {
    None,
    GlobalPitch,
    Osc1Pitch,
    Osc2Pitch,
    Osc1Level,
    Osc2Level,
    NoiseLevel,
    HpfCutoff,
    HpfResonance,
    LpfCutoff,
    LpfResonance,
    AmpLevel
};
constexpr int kNumModDestinations = 12; // 含 None
const char* modDestinationKey(ModDestination destination);

const char* syncDivisionKey(SyncDivision division);

} // namespace subnext::engine
