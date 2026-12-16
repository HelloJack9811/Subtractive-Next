#pragma once
// Destination 模式求值（架构 7.3 / 7.4）：
// 7 个源 ×（1 个 Destination + 1 个 Depth），纯加法、逐采样；多源同目标相加。
// Depth 满量程按目标自然单位：Pitch ±48 st、Cutoff ±8 oct、Level / Res ±100%。

#include "engine/EngineParams.h"
#include "engine/EngineTypes.h"

namespace subnext::engine {

// Depth = ±1 时的目标满量程（自然单位）。
float modTargetFullScale(ModDestination destination);

// 11 个调制目标的逐采样累加结果（自然单位；最终钳制在施加处完成）。
struct ModSums {
    float globalPitchSt = 0.0f; // 半音
    float osc1PitchSt = 0.0f;
    float osc2PitchSt = 0.0f;
    float osc1LevelPct = 0.0f;  // 百分比百分点
    float osc2LevelPct = 0.0f;
    float noiseLevelPct = 0.0f;
    float hpfCutoffOct = 0.0f;  // 八度
    float hpfResPct = 0.0f;
    float lpfCutoffOct = 0.0f;
    float lpfResPct = 0.0f;
    float ampLevelPct = 0.0f;
};

// 块首预计算：Destination 索引（None = -1）与 depthScaled = depthNorm × 满量程。
struct ModPrecompute {
    int destIndex[kNumModSources] = { -1, -1, -1, -1, -1, -1, -1, -1 };
    float depthScaled[kNumModSources] = { 0, 0, 0, 0, 0, 0, 0, 0 };

    void prepare(const EngineParams& params);

    // 逐采样求值：跳过 None 与 depthScaled == 0 的源（架构 7.6）。
    void evaluate(const float sourceValues[kNumModSources], ModSums& sums) const;
};

} // namespace subnext::engine
