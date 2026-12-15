#pragma once
// 12 dB/oct TPT（ZDF）状态变量滤波器（D1、D2、D5）。
// Resonance 0..1，100% 自激；共振路径软限幅 + 适度增益补偿（架构 6.4）。
// 每采样更新截止频率（调制逐采样）。

namespace subnext::dsp {

class SvfFilter
{
public:
    enum class Mode { HighPass, LowPass };

    void reset()
    {
        ic1_ = 0.0f;
        ic2_ = 0.0f;
    }

    // 截止频率合成（纯函数，可单测）：
    // fc = clamp(2^(log2(base) + keyOct + modOct), 20, min(20000, 0.45·fs))
    // keyOct = keytrack01 × (noteNumber − 60) / 12
    static float computeCutoffHz(float baseCutoffHz, float keytrack01, int noteNumber,
                                 float modOctaves, double sampleRate);

    // 处理一个采样。resonance01 ∈ [0,1]，1 = 自激。
    float process(Mode mode, float input, float cutoffHz, float resonance01, double sampleRate);

private:
    float ic1_ = 0.0f;
    float ic2_ = 0.0f;
};

} // namespace subnext::dsp
