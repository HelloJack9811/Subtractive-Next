#pragma once
// FX2 总线处理器（架构 8.3）：立体声双延迟封装，Time 50 ms 平滑、Link、
// Ping-Pong、Tone、Tempo Sync（v1.0 用 global.bpm；后续 VST3 优先宿主 BPM）、Feedback 封顶 95%。

#include "dsp/DelayFx.h"
#include "dsp/DspTypes.h"
#include "engine/EngineParams.h"

namespace subnext::engine {

class Fx2Processor
{
public:
    void prepare(double sampleRate);
    void clear();

    // Tempo Sync 分档时间换算（纯函数，可单测）：clamp(beats·60/BPM, 1 ms, 4 s)。
    static float syncedDelaySeconds(dsp::SyncDivision division, float bpm);

    // 块首调用：目标值更新（Time 平滑 50 ms，其余 20 ms）。
    void updateTargets(const Fx2Params& params, float bpm);

    // 逐采样处理：输入立体声干声，输出已按 Mix 混合。
    void processSample(float inL, float inR, float& outL, float& outR);

    // —— 测试观察：块首换算后的目标延迟（秒）——
    float targetSecL() const { return targetSecL_; }
    float targetSecR() const { return targetSecR_; }

private:
    dsp::DelayFx fx_;
    float targetSecL_ = 0.35f, targetSecR_ = 0.35f;
    float smSecL_ = 0.35f, smSecR_ = 0.35f;
    float targetFb_ = 0.35f, smFb_ = 0.35f;
    float targetMix_ = 0.0f, smMix_ = 0.0f;
    float targetTone_ = 8000.0f, smTone_ = 8000.0f;
    bool pingpong_ = false;
    double fs_ = 48000.0;
};

} // namespace subnext::engine
