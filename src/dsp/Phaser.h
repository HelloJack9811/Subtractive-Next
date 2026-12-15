#pragma once
// 固定 6 级一阶全通移相器（架构 8.2，H4）：
// LFO 调制全通中心频率（L / R 相位差 90° 产生宽度），最后一级输出引回输入作 Feedback
// （0–90%，内部乘安全系数并软限幅）；干湿按 Mix 混合。
// 每级系数 a = (tan(π·f/fs) − 1) / (tan(π·f/fs) + 1)，传递 y = a·x + x₁ − a·y₁。

#include "dsp/Lfo.h"

namespace subnext::dsp {

class Phaser
{
public:
    void prepare(double sampleRate);
    void clear();

    // feedback01 ∈ [0, 0.9]（调用方钳制）。
    void process(float input, float rateHz, float depth01, float centerHz,
                 float feedback01, float mix01, float& outL, float& outR);

private:
    static constexpr int kStages = 6;

    Lfo lfoL_, lfoR_;
    float x1_[2][kStages] = {};
    float y1_[2][kStages] = {};
    float wet_[2] = { 0.0f, 0.0f };
    float fbState_ = 0.0f;
    double fs_ = 48000.0;
};

} // namespace subnext::dsp
