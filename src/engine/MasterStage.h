#pragma once
// Master Stage（架构 8.4，B7）：Master Volume（dB → 线性，20 ms 平滑，−60 dB 视为静音）
// + 软限幅兜底（softSaturate，0.9 拐点；输出钳制在 ±1.0 内）。

#include "dsp/DspCommon.h"

namespace subnext::engine {

class MasterStage
{
public:
    void prepare(double sampleRate)
    {
        fs_ = sampleRate;
        smooth_ = 1.0f - std::exp(-1.0f / (0.02f * static_cast<float>(sampleRate))); // 20 ms
        gain_ = 1.0f;
        target_ = 1.0f;
    }

    // 块首设置目标音量。
    void setTargetDb(float volumeDb)
    {
        if (volumeDb <= -59.5f)
            target_ = 0.0f; // −60 dB 视为静音
        else
            target_ = static_cast<float>(dsp::dbToGain(
                dsp::clamp(static_cast<double>(volumeDb), -60.0, 12.0)));
    }

    // 逐采样：增益平滑 + 软限幅。
    void processSample(float& ioL, float& ioR)
    {
        gain_ += (target_ - gain_) * smooth_;
        ioL = dsp::softSaturate(ioL * gain_);
        ioR = dsp::softSaturate(ioR * gain_);
    }

private:
    double fs_ = 48000.0;
    float smooth_ = 0.0f;
    float gain_ = 1.0f;
    float target_ = 1.0f;
};

} // namespace subnext::engine
