#pragma once
// 参数快照（架构 4.3）：纯数据结构，字段使用自然单位（Hz、ms、0..1 电平、枚举）。
// 成员默认值即 Init 音色（ui-controls.md）：OSC1 Saw 100%、OSC2 0%、Noise 0%、
// HPF 20 Hz、LPF 12 kHz、FX1 Off、全部路由 None / 0。
// 引擎测试直接构造本结构，不依赖 APVTS 或 JUCE 处理器。

#include "engine/EngineTypes.h"

namespace subnext::engine {

// 一个调制源的 Destination / Depth（Depth 归一化 -1..+1）。
struct ModRouting {
    ModDestination destination = ModDestination::None;
    float depthNorm = 0.0f;
};

struct OscParams {
    OscWaveform wave = OscWaveform::Saw;
    int octave = 0;          // -4..+4
    int semi = 0;            // -12..+12
    float fineCents = 0.0f;  // -100..+100
    float level = 1.0f;      // 0..1（ui-controls 的 % / 100）
};

struct NoiseParams {
    NoiseType type = NoiseType::White;
    float level = 0.0f;      // 0..1
};

struct FilterParams {
    float cutoffHz = 12000.0f; // 20..20000（HPF Init 为 20）
    float resonance = 0.0f;    // 0..1（100% 自激）
    float keytrack = 0.0f;     // 0..1
};

// 线性 ADSR（E1）；时间单位 ms，电平 0..1。
struct AdsrParams {
    float attackMs = 5.0f;
    float decayMs = 200.0f;
    float sustain = 1.0f;
    float releaseMs = 100.0f;
};

// Amp（E2、E3）：EG + Velocity 灵敏度 + Amp Level + 重触发模式。
struct AmpParams {
    AdsrParams eg;                 // Init: 5 / 200 / 100% / 100
    float velocitySens = 0.5f;     // 0..1，硬连 VCA
    float level = 1.0f;            // 0..1
    EnvTrigger envTrigger = EnvTrigger::Reset;
};

struct LfoParams {
    LfoShape shape = LfoShape::Sine;
    float rateHz = 5.0f;           // 0.01..50，sync = false 时生效
    bool sync = false;
    SyncDivision division = SyncDivision::Quarter;
    bool keySync = true;           // Note On 重置相位（默认开，F3）
};

// ---- FX1 / FX2 参数（架构 8；电平类 0..1）----
struct ChorusParams {
    float rate = 0.6f;   // Hz（ui-controls 默认）
    float depth = 0.5f;
    float mix = 0.5f;
};

struct EnsembleParams {
    float rate = 0.7f;
    float depth = 0.6f;
    float mix = 0.5f;
};

struct PhaserParams {
    float rate = 0.4f;
    float depth = 0.7f;
    float centerHz = 800.0f;
    float feedback = 0.35f; // 0..0.9
    float mix = 0.5f;
};

struct Fx1Params {
    Fx1Mode mode = Fx1Mode::Off; // Init: Off（H1：切换模式时该模式参数重置为默认值）
    ChorusParams chorus;
    EnsembleParams ensemble;
    PhaserParams phaser;
};

struct Fx2Params {
    bool sync = false;
    SyncDivision division = SyncDivision::Eighth;
    float timeMsL = 350.0f;  // 1..4000
    float timeMsR = 350.0f;
    bool link = true;
    float feedback = 0.35f;  // 0..0.95
    float mix = 0.0f;        // Init: 0（全干）
    float toneHz = 8000.0f;  // 200..20000
    bool pingpong = false;
};

struct EngineParams {
    // 全局
    VoiceMode voiceMode = VoiceMode::Poly;
    float pitchBendRange = 2.0f;   // 0..12 半音
    float bpm = 120.0f;            // 40..240（无宿主 BPM 时使用）
    float masterVolumeDb = 0.0f;   // -60..+12（M4 Master Stage 使用）

    // 声源
    OscParams osc1;
    OscParams osc2 { OscWaveform::Saw, 0, 0, 0.0f, 0.0f }; // Init: level 0
    NoiseParams noise;

    // 滤波器
    FilterParams hpf { 20.0f, 0.0f, 0.0f };    // Init cutoff 20 Hz
    FilterParams lpf;                          // Init cutoff 12000 Hz

    // 包络
    AmpParams amp;
    AdsrParams eg2;                // Init: 5 / 300 / 100% / 100（EG2 恒为 Reset 重触发）
    AdsrParams eg3;                // v1.2：自由调制源，与 EG2 同规格同默认值

    // LFO
    LfoParams lfo1;
    LfoParams lfo2;

    // Destination 模式：7 个源各自的 Destination / Depth（索引 = ModSource）。
    ModRouting routing[kNumModSources];

    // 全局效果与输出（masterVolumeDb 在上方全局区）。
    Fx1Params fx1;
    Fx2Params fx2;

    static EngineParams makeInit() { return {}; }
};

} // namespace subnext::engine
