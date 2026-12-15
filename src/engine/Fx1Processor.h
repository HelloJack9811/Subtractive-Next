#pragma once
// FX1 总线处理器（架构 8.2）：Off / Chorus / Ensemble / Phaser 四选一。
// H1：切换模式时，进入模式的参数立即重置为该模式默认值（Fx1Defaults），
// 随后的块以快照值为平滑目标（M5 参数层会同步把 APVTS 值写成默认值）。
// 输入单声道，输出立体声；Off 为单声道直通复制。

#include "dsp/Chorus.h"
#include "dsp/Ensemble.h"
#include "dsp/Phaser.h"
#include "engine/EngineParams.h"

namespace subnext::engine {

// 各模式默认值（ui-controls.md 第 9 节；H1 重置与 Init 的共同来源）。
struct Fx1Defaults
{
    static ChorusParams chorus() { return { 0.6f, 0.5f, 0.5f }; }
    static EnsembleParams ensemble() { return { 0.7f, 0.6f, 0.5f }; }
    static PhaserParams phaser() { return { 0.4f, 0.7f, 800.0f, 0.35f, 0.5f }; }
};

class Fx1Processor
{
public:
    void prepare(double sampleRate);
    void clear();

    // 块首调用：模式切换检测与目标值更新（含 H1 重置）。
    void updateTargets(const Fx1Params& params);

    // 逐采样处理（内部参数按 20 ms 平滑）。
    void processSample(float inputMono, float& outL, float& outR);

    Fx1Mode mode() const { return mode_; }

    // —— 测试观察：当前已应用（平滑目标）的模式参数 ——
    ChorusParams appliedChorus() const { return appliedChorus_; }
    EnsembleParams appliedEnsemble() const { return appliedEnsemble_; }
    PhaserParams appliedPhaser() const { return appliedPhaser_; }

private:
    void switchTo_(Fx1Mode newMode);

    Fx1Mode mode_ = Fx1Mode::Off;
    ChorusParams appliedChorus_ = Fx1Defaults::chorus();
    EnsembleParams appliedEnsemble_ = Fx1Defaults::ensemble();
    PhaserParams appliedPhaser_ = Fx1Defaults::phaser();

    // 平滑后的实际值（20 ms，初值）。
    ChorusParams smChorus_ = Fx1Defaults::chorus();
    EnsembleParams smEnsemble_ = Fx1Defaults::ensemble();
    PhaserParams smPhaser_ = Fx1Defaults::phaser();

    dsp::Chorus chorus_;
    dsp::Ensemble ensemble_;
    dsp::Phaser phaser_;
    double fs_ = 48000.0;
};

} // namespace subnext::engine
