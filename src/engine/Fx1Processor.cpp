#include "engine/Fx1Processor.h"

#include <cmath>

namespace subnext::engine {

namespace {
float smoothStep(float current, float target, double fs)
{
    const float a = 1.0f - std::exp(-1.0f / (0.02f * static_cast<float>(fs))); // 20 ms
    return current + (target - current) * a;
}

float clamp01f(float v) { return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v); }

float clampRate(float hz) { return hz < 0.05f ? 0.05f : (hz > 10.0f ? 10.0f : hz); }
} // namespace

void Fx1Processor::prepare(double sampleRate)
{
    fs_ = sampleRate;
    chorus_.prepare(sampleRate);
    ensemble_.prepare(sampleRate);
    phaser_.prepare(sampleRate);
    mode_ = Fx1Mode::Off;
    appliedChorus_ = smChorus_ = Fx1Defaults::chorus();
    appliedEnsemble_ = smEnsemble_ = Fx1Defaults::ensemble();
    appliedPhaser_ = smPhaser_ = Fx1Defaults::phaser();
}

void Fx1Processor::clear()
{
    chorus_.clear();
    ensemble_.clear();
    phaser_.clear();
}

// H1：进入某个模式时，该模式参数组立即写入默认值（音频线程侧）。
void Fx1Processor::switchTo_(Fx1Mode newMode)
{
    mode_ = newMode;
    switch (newMode) {
    case Fx1Mode::Chorus:
        appliedChorus_ = Fx1Defaults::chorus();
        smChorus_ = Fx1Defaults::chorus();
        break;
    case Fx1Mode::Ensemble:
        appliedEnsemble_ = Fx1Defaults::ensemble();
        smEnsemble_ = Fx1Defaults::ensemble();
        break;
    case Fx1Mode::Phaser:
        appliedPhaser_ = Fx1Defaults::phaser();
        smPhaser_ = Fx1Defaults::phaser();
        phaser_.clear(); // 切入时清零旧状态，避免切换爆音（8.2）
        break;
    case Fx1Mode::Off:
        break;
    }
}

void Fx1Processor::updateTargets(const Fx1Params& params)
{
    if (params.mode != mode_) {
        switchTo_(params.mode);
        return; // 切换当块以默认值为目标（快照值随后由参数层重置，4.5）
    }

    switch (mode_) {
    case Fx1Mode::Chorus:
        appliedChorus_ = { clampRate(params.chorus.rate),
                           clamp01f(params.chorus.depth), clamp01f(params.chorus.mix) };
        break;
    case Fx1Mode::Ensemble:
        appliedEnsemble_ = { clampRate(params.ensemble.rate),
                             clamp01f(params.ensemble.depth), clamp01f(params.ensemble.mix) };
        break;
    case Fx1Mode::Phaser:
        appliedPhaser_ = { clampRate(params.phaser.rate), clamp01f(params.phaser.depth),
                           params.phaser.centerHz < 20.0f
                               ? 20.0f
                               : (params.phaser.centerHz > 20000.0f ? 20000.0f
                                                                    : params.phaser.centerHz),
                           clamp01f(params.phaser.feedback), clamp01f(params.phaser.mix) };
        break;
    case Fx1Mode::Off:
        break;
    }
}

void Fx1Processor::processSample(float inputMono, float& outL, float& outR)
{
    switch (mode_) {
    case Fx1Mode::Off:
        outL = outR = inputMono; // 单声道直通复制（8.1）
        return;

    case Fx1Mode::Chorus:
        smChorus_.rate = smoothStep(smChorus_.rate, appliedChorus_.rate, fs_);
        smChorus_.depth = smoothStep(smChorus_.depth, appliedChorus_.depth, fs_);
        smChorus_.mix = smoothStep(smChorus_.mix, appliedChorus_.mix, fs_);
        chorus_.process(inputMono, smChorus_.rate, smChorus_.depth, smChorus_.mix, outL, outR);
        return;

    case Fx1Mode::Ensemble:
        smEnsemble_.rate = smoothStep(smEnsemble_.rate, appliedEnsemble_.rate, fs_);
        smEnsemble_.depth = smoothStep(smEnsemble_.depth, appliedEnsemble_.depth, fs_);
        smEnsemble_.mix = smoothStep(smEnsemble_.mix, appliedEnsemble_.mix, fs_);
        ensemble_.process(inputMono, smEnsemble_.rate, smEnsemble_.depth, smEnsemble_.mix,
                          outL, outR);
        return;

    case Fx1Mode::Phaser:
        smPhaser_.rate = smoothStep(smPhaser_.rate, appliedPhaser_.rate, fs_);
        smPhaser_.depth = smoothStep(smPhaser_.depth, appliedPhaser_.depth, fs_);
        smPhaser_.mix = smoothStep(smPhaser_.mix, appliedPhaser_.mix, fs_);
        smPhaser_.centerHz = smoothStep(smPhaser_.centerHz, appliedPhaser_.centerHz, fs_);
        smPhaser_.feedback = smoothStep(smPhaser_.feedback, appliedPhaser_.feedback, fs_);
        phaser_.process(inputMono, smPhaser_.rate, smPhaser_.depth, smPhaser_.centerHz,
                        smPhaser_.feedback, smPhaser_.mix, outL, outR);
        return;
    }
    outL = outR = inputMono;
}

} // namespace subnext::engine
