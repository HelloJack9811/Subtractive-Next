#pragma once
// 振荡器（C1、C2、C5）：5 档离散波形 + PolyBLEP 抗混叠 + 相位。
// 每次触发由声部调用 reset() 将相位归零（C5）；波形切换立即生效、不交叉淡化（C2）。

#include "dsp/DspTypes.h"

namespace subnext::dsp {

// 音高（半音，连续 MIDI 音符号）转频率，并钳制到 [8, min(20000, 0.45·fs)] Hz。
float oscPitchToFreq(float pitchSemitones, double sampleRate);

class Oscillator
{
public:
    // 相位重置（C5：每次 Note On 触发时 φ = 0）。
    void reset() { phase_ = 0.0f; }
    void setPhase(float p) { phase_ = p; }
    float phase() const { return phase_; }

    // 生成一个采样。freqHz 须经 oscPitchToFreq / clampOscFreq 钳制。
    float process(OscWaveform wave, float freqHz, double sampleRate);

private:
    static float polyBlep(float t, float dt);

    float phase_ = 0.0f;
};

} // namespace subnext::dsp
