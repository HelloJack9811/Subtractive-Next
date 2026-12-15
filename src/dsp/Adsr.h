#pragma once
// 线性 ADSR（E1）：Amp EG 与 EG2 共用实现，每采样推进一次。
// 触发行为（E3）：Reset 从 0 开始；Legato 从当前电平继续（不跳回 0）。

namespace subnext::dsp {

enum class AdsrState { Idle, Attack, Decay, Sustain, Release };

class Adsr
{
public:
    void setSampleRate(double fs) { fs_ = fs; }

    // 触发。legatoContinue = true（EnvTrigger::Legato）时从当前电平继续 Attack。
    void trigger(bool legatoContinue);

    // 松键。releaseMs 取当前参数（由声部传入）。
    void noteOff(float releaseMs);

    // 每采样推进。参数为当前块的快照值（attack/decay/release 单位 ms，sustain 0..1）。
    void process(float attackMs, float decayMs, float sustain, float releaseMs);

    void reset()
    {
        state_ = AdsrState::Idle;
        level_ = 0.0f;
    }

    float value() const { return level_; }
    AdsrState state() const { return state_; }

private:
    double fs_ = 48000.0;
    float level_ = 0.0f;
    float releaseInc_ = 0.0f;
    AdsrState state_ = AdsrState::Idle;
};

} // namespace subnext::dsp
