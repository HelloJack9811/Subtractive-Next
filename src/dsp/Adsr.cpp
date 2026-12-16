#include "dsp/Adsr.h"

#include <algorithm>
#include <cmath>

namespace subnext::dsp {

namespace {
constexpr float kLn10 = 2.302585092994046f;
constexpr float kSnapDistance = 0.001f; // Decay 末端吸附距离（距 sustain）
constexpr float kReleaseFloor = 1.0e-4f; // Release 末端吸附电平
} // namespace

void Adsr::trigger(bool legatoContinue)
{
    if (legatoContinue && state_ != AdsrState::Idle) {
        // 从当前电平继续线性 Attack，不跳回 0。
        state_ = AdsrState::Attack;
        return;
    }
    state_ = AdsrState::Attack;
    level_ = 0.0f;
}

void Adsr::noteOff(float releaseMs)
{
    if (state_ == AdsrState::Idle || level_ <= 0.0f) {
        state_ = AdsrState::Idle;
        level_ = 0.0f;
        return;
    }
    const float releaseSamples = std::max(releaseMs * 0.001f * static_cast<float>(fs_), 1.0f);
    releaseG_ = std::exp(-kLn10 / releaseSamples); // 90% 语义：N 个采样后余 10%
    state_ = AdsrState::Release;
}

void Adsr::process(float attackMs, float decayMs, float sustain, float releaseMs)
{
    switch (state_) {
    case AdsrState::Attack: {
        // 线性上升（保持不变）。
        const float inc = 1.0f / (attackMs * 0.001f * static_cast<float>(fs_));
        level_ += inc;
        if (level_ >= 1.0f) {
            level_ = 1.0f;
            state_ = AdsrState::Decay;
        }
        break;
    }
    case AdsrState::Decay: {
        // 指数下降：向 sustain 收敛，decayMs 内走完剩余距离的 90%。
        const float n = std::max(decayMs * 0.001f * static_cast<float>(fs_), 1.0f);
        const float g = std::exp(-kLn10 / n);
        level_ = sustain + (level_ - sustain) * g;
        if (level_ - sustain <= kSnapDistance || level_ <= sustain) {
            level_ = sustain;
            state_ = AdsrState::Sustain;
        }
        break;
    }
    case AdsrState::Sustain:
        level_ = sustain;
        break;
    case AdsrState::Release:
        // Release 斜率在 noteOff 时按当前电平与 90% 语义确定，保持指数形状。
        level_ *= releaseG_;
        if (level_ <= kReleaseFloor) {
            level_ = 0.0f;
            state_ = AdsrState::Idle;
        }
        break;
    case AdsrState::Idle:
        level_ = 0.0f;
        break;
    }
}

} // namespace subnext::dsp
