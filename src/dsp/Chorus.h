#pragma once
// 经典两路立体声 BBD 风格 Chorus（架构 8.2，H2）：
// L / R 各一条调制延迟线，LFO 反相（0° / 180°）；
// 基延迟约 12 ms，Depth 100% 时调制幅度约 ±6 ms（初值）；无反馈；干湿按 Mix 线性混合。

#include "dsp/DelayLine.h"
#include "dsp/Lfo.h"

namespace subnext::dsp {

class Chorus
{
public:
    void prepare(double sampleRate)
    {
        fs_ = sampleRate;
        lineL_.prepare(sampleRate, 0.03f); // 30 ms 上限（12 + 6 + 余量）
        lineR_.prepare(sampleRate, 0.03f);
        lfoL_.reset();
        lfoR_.reset();
        lfoR_.setPhase(0.5f); // 180° 反相
    }

    void clear()
    {
        lineL_.clear();
        lineR_.clear();
    }

    // 单声道输入 → 立体声湿声（Mix 混合在调用方或此处皆可；此处输出已混合）。
    void process(float input, float rateHz, float depth01, float mix01,
                 float& outL, float& outR);

private:
    DelayLine lineL_, lineR_;
    Lfo lfoL_, lfoR_;
    double fs_ = 48000.0;
};

} // namespace subnext::dsp
