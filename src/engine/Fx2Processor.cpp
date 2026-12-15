#include "engine/Fx2Processor.h"

#include <algorithm>
#include <cmath>

namespace subnext::engine {

namespace {
constexpr float kTimeSmoothSec = 0.05f; // Time 平滑 50 ms（架构 8.3）
constexpr float kParamSmoothSec = 0.02f;

float smoothStep(float current, float target, double fs, float timeSec)
{
    const float a = 1.0f - std::exp(-1.0f / (timeSec * static_cast<float>(fs)));
    return current + (target - current) * a;
}
} // namespace

void Fx2Processor::prepare(double sampleRate)
{
    fs_ = sampleRate;
    fx_.prepare(sampleRate);
    targetSecL_ = targetSecR_ = smSecL_ = smSecR_ = 0.35f;
    targetFb_ = smFb_ = 0.35f;
    targetMix_ = smMix_ = 0.0f;
    targetTone_ = smTone_ = 8000.0f;
    pingpong_ = false;
}

void Fx2Processor::clear()
{
    fx_.clear();
}

float Fx2Processor::syncedDelaySeconds(dsp::SyncDivision division, float bpm)
{
    const float beats = dsp::lfoBeatsPerCycle(division);
    if (bpm <= 0.0f || beats <= 0.0f)
        return 0.35f;
    return std::clamp(beats * 60.0f / bpm, 0.001f, 4.0f);
}

void Fx2Processor::updateTargets(const Fx2Params& params, float bpm)
{
    pingpong_ = params.pingpong;
    targetFb_ = std::clamp(params.feedback, 0.0f, 0.95f);
    targetMix_ = std::clamp(params.mix, 0.0f, 1.0f);
    targetTone_ = std::clamp(params.toneHz, 200.0f, 20000.0f);

    if (params.sync) {
        // 同步模式 L/R 使用同一时间（Link 不起作用，8.3）。
        const float sec = syncedDelaySeconds(params.division, bpm);
        targetSecL_ = targetSecR_ = sec;
        return;
    }

    const auto msToSec = [](float ms) {
        return std::clamp(ms, 1.0f, 4000.0f) * 0.001f;
    };
    targetSecL_ = msToSec(params.timeMsL);
    targetSecR_ = msToSec(params.link ? params.timeMsL : params.timeMsR);
}

void Fx2Processor::processSample(float inL, float inR, float& outL, float& outR)
{
    smSecL_ = smoothStep(smSecL_, targetSecL_, fs_, kTimeSmoothSec);
    smSecR_ = smoothStep(smSecR_, targetSecR_, fs_, kTimeSmoothSec);
    smFb_ = smoothStep(smFb_, targetFb_, fs_, kParamSmoothSec);
    smMix_ = smoothStep(smMix_, targetMix_, fs_, kParamSmoothSec);
    smTone_ = smoothStep(smTone_, targetTone_, fs_, kParamSmoothSec);

    float wetL = 0.0f, wetR = 0.0f;
    fx_.process(inL, inR, smSecL_, smSecR_, smFb_, smTone_, pingpong_, wetL, wetR);

    outL = inL + (wetL - inL) * smMix_;
    outR = inR + (wetR - inR) * smMix_;
}

} // namespace subnext::engine
