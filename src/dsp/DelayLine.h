#pragma once
// 分数延迟线（线性插值）。Chorus / Ensemble / DelayFx 共用。
// prepare 时一次性分配；音频线程内只做读写，无动态内存。

#include <vector>

namespace subnext::dsp {

class DelayLine
{
public:
    void prepare(double sampleRate, float maxSeconds)
    {
        fs_ = sampleRate;
        size_ = std::max<size_t>(8, static_cast<size_t>(maxSeconds * sampleRate) + 2);
        buf_.assign(size_, 0.0f);
        writePos_ = 0;
    }

    void clear()
    {
        std::fill(buf_.begin(), buf_.end(), 0.0f);
        writePos_ = 0;
    }

    // 读取 writePos 往回 delaySamples 处的值（线性插值；delaySamples 需 ≥ 1 且 < size-2）。
    float read(float delaySamples) const
    {
        float readPos = static_cast<float>(writePos_) - delaySamples;
        while (readPos < 0.0f)
            readPos += static_cast<float>(size_);
        while (readPos >= static_cast<float>(size_))
            readPos -= static_cast<float>(size_);
        const auto i0 = static_cast<size_t>(readPos);
        const float frac = readPos - static_cast<float>(i0);
        const size_t i1 = (i0 + 1) % size_;
        return buf_[i0] + (buf_[i1] - buf_[i0]) * frac;
    }

    void write(float value)
    {
        buf_[writePos_] = value;
        writePos_ = (writePos_ + 1) % size_;
    }

    double sampleRate() const { return fs_; }
    size_t size() const { return size_; }

private:
    std::vector<float> buf_;
    size_t size_ = 8;
    size_t writePos_ = 0;
    double fs_ = 48000.0;
};

} // namespace subnext::dsp
