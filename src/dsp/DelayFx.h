#pragma once
// 立体声双延迟线 + Ping-Pong（FX2 核心，架构 8.3）。
// 普通模式：wetL = DelayL(inL + Tone(wetL)·fb)，右声道对称；
// Ping-Pong：输入取单声道和进 L 线，反馈交叉（wetL→R 线，wetR→L 线），左右交替出回声。
// 反馈上限由调用方钳制（≤ 0.95）；Tone 为反馈回路一阶低通。
// 延迟时间由调用方平滑后传入（秒），插值读取产生自然的时间滑动。

#include "dsp/DelayLine.h"
#include "dsp/DspCommon.h"

namespace subnext::dsp {

class DelayFx
{
public:
    void prepare(double sampleRate)
    {
        fs_ = sampleRate;
        lineL_.prepare(sampleRate, 4.0f); // 最大 4 s（架构 8.3）
        lineR_.prepare(sampleRate, 4.0f);
    }

    void clear()
    {
        lineL_.clear();
        lineR_.clear();
        toneL_.reset();
        toneR_.reset();
    }

    // delaySecL/R 已是平滑后的目标延迟；feedback01 ∈ [0, 0.95]。
    void process(float inL, float inR, float delaySecL, float delaySecR,
                 float feedback01, float toneHz, bool pingpong,
                 float& wetL, float& wetR)
    {
        const float fb = feedback01 < 0.0f ? 0.0f : (feedback01 > 0.95f ? 0.95f : feedback01);
        const float a = OnePoleLowpass::coefficientFor(toneHz < 200.0f ? 200.0f : toneHz, fs_);
        toneL_.setCoefficient(a);
        toneR_.setCoefficient(a);

        float dL = delaySecL * static_cast<float>(fs_);
        float dR = delaySecR * static_cast<float>(fs_);
        const float maxD = static_cast<float>(lineL_.size()) - 4.0f;
        dL = dL < 1.0f ? 1.0f : (dL > maxD ? maxD : dL);
        dR = dR < 1.0f ? 1.0f : (dR > maxD ? maxD : dR);

        if (!pingpong) {
            wetL = lineL_.read(dL);
            wetR = lineR_.read(dR);
            lineL_.write(inL + toneL_.process(wetL) * fb);
            lineR_.write(inR + toneR_.process(wetR) * fb);
        } else {
            const float mono = 0.5f * (inL + inR);
            wetL = lineL_.read(dL);
            wetR = lineR_.read(dR);
            // 反馈交叉：wetL 经 Tone 进 R 线，wetR 经 Tone 进 L 线（8.3）。
            lineL_.write(mono + toneL_.process(wetR) * fb);
            lineR_.write(toneR_.process(wetL) * fb);
        }
    }

private:
    DelayLine lineL_, lineR_;
    OnePoleLowpass toneL_, toneR_;
    double fs_ = 48000.0;
};

} // namespace subnext::dsp
