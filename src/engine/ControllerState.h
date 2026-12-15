#pragma once
// 全局控制器（架构 5.1 / 7.5）：ModWheel、Expression、Pitch Bend、Sustain。
// CC / 弯音目标由 MIDI 事件设置，逐采样平滑后供所有声部读取（所有声部读同一值）。

#include <cmath>

namespace subnext::engine {

class ControllerState
{
public:
    void prepare(double sampleRate)
    {
        fs_ = sampleRate;
        // 一阶平滑，时间常数约 5 ms。
        smooth_ = 1.0f - std::exp(-1.0f / (0.005f * static_cast<float>(sampleRate)));
    }

    void reset()
    {
        modWheelTarget_ = expressionTarget_ = pitchBendTarget_ = 0.0f;
        modWheel_ = expression_ = pitchBend_ = 0.0f;
        sustain_ = false;
    }

    void setModWheel(float value01) { modWheelTarget_ = value01; }
    void setExpression(float value01) { expressionTarget_ = value01; }
    void setPitchBend(float valueMinus1Plus1) { pitchBendTarget_ = valueMinus1Plus1; }
    void setSustain(bool on) { sustain_ = on; }
    bool sustain() const { return sustain_; }

    // 每采样调用一次；所有声部读到同一平滑值（7.5）。
    void tick()
    {
        modWheel_ += (modWheelTarget_ - modWheel_) * smooth_;
        expression_ += (expressionTarget_ - expression_) * smooth_;
        pitchBend_ += (pitchBendTarget_ - pitchBend_) * smooth_;
    }

    float modWheel() const { return modWheel_; }
    float expression() const { return expression_; }
    float pitchBend() const { return pitchBend_; }

private:
    double fs_ = 48000.0;
    float smooth_ = 0.0f;
    float modWheelTarget_ = 0.0f, expressionTarget_ = 0.0f, pitchBendTarget_ = 0.0f;
    float modWheel_ = 0.0f, expression_ = 0.0f, pitchBend_ = 0.0f;
    bool sustain_ = false;
};

} // namespace subnext::engine
