#pragma once
// LFO（F1、F2、F3）：Sine / Triangle / Square，双极 -1..+1。
// 自由 Hz 或 Tempo Sync（6 档直分）；相位由声部持有，Key Sync 在触发时由声部 reset()。

#include "dsp/DspTypes.h"

namespace subnext::dsp {

class Lfo
{
public:
    void reset() { phase_ = 0.0f; }
    void setPhase(float p) { phase_ = p; }
    float phase() const { return phase_; }

    // freqHz：sync = false 时为 rate；sync = true 时用 lfoSyncedFreq(division, bpm)。
    float process(LfoShape shape, float freqHz, double sampleRate);

private:
    float phase_ = 0.0f;
};

} // namespace subnext::dsp
