#include "dsp/Adsr.h"

#include <algorithm>

namespace subnext::dsp {

void Adsr::trigger(bool legatoContinue)
{
    if (legatoContinue && state_ != AdsrState::Idle) {
        // 从当前电平继续上升，不跳回 0（线性 Attack 斜率不变，更快到达 1）。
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
    const float releaseSamples = releaseMs * 0.001f * static_cast<float>(fs_);
    releaseInc_ = releaseSamples > 0.0f ? level_ / releaseSamples : level_;
    state_ = AdsrState::Release;
}

void Adsr::process(float attackMs, float decayMs, float sustain, float releaseMs)
{
    switch (state_) {
    case AdsrState::Attack: {
        const float inc = 1.0f / (attackMs * 0.001f * static_cast<float>(fs_));
        level_ += inc;
        if (level_ >= 1.0f) {
            level_ = 1.0f;
            state_ = AdsrState::Decay;
        }
        break;
    }
    case AdsrState::Decay: {
        const float dec = (1.0f - sustain) / (decayMs * 0.001f * static_cast<float>(fs_));
        level_ -= dec;
        if (level_ <= sustain) {
            level_ = sustain;
            state_ = AdsrState::Sustain;
        }
        break;
    }
    case AdsrState::Sustain:
        level_ = sustain;
        break;
    case AdsrState::Release:
        // Release 斜率在 noteOff 时按当前电平一次算好，保持线性（E1）。
        level_ -= releaseInc_;
        if (level_ <= 0.0f) {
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
