#pragma once
// 经典三路 BBD 合奏（Juno 风格，架构 8.2，H3）：
// 三条调制延迟线，LFO 相位 0° / 120° / 240°；基延迟约 8 / 14 / 20 ms（初值），
// Depth 100% 调制幅度约 ±5 ms（初值）；无反馈。
// 立体声合成：wetL = (线1 + 线3) / 2，wetR = (线2 + 线3) / 2，再做干湿混合。

#include "dsp/DelayLine.h"
#include "dsp/Lfo.h"

namespace subnext::dsp {

class Ensemble
{
public:
    void prepare(double sampleRate)
    {
        fs_ = sampleRate;
        for (auto& line : lines_)
            line.prepare(sampleRate, 0.03f);
        for (int i = 0; i < 3; ++i) {
            lfos_[i].reset();
            lfos_[i].setPhase(static_cast<float>(i) / 3.0f); // 0° / 120° / 240°
        }
    }

    void clear()
    {
        for (auto& line : lines_)
            line.clear();
    }

    void process(float input, float rateHz, float depth01, float mix01,
                 float& outL, float& outR);

private:
    DelayLine lines_[3];
    Lfo lfos_[3];
    double fs_ = 48000.0;
};

} // namespace subnext::dsp
