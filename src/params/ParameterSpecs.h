#pragma once
// 参数规格表（M0 草案）：类型、范围、默认值、单位、对数标志与选项键。
// 数据来源：docs/ui-controls.md（78 个参数）。M5 在此之上生成 APVTS 布局。

#include <vector>

namespace subnext::params {

enum class ParamKind {
    Float,  // 连续参数（AudioParameterFloat；logarithmic=true 时用对数映射）
    Int,    // 整数离散参数（AudioParameterInt）
    Choice, // 选项参数（AudioParameterChoice；options = 稳定选项键）
    Bool    // 布尔参数（AudioParameterBool）
};

struct ParamSpec {
    const char* id;               // ParameterIDs.h 中的 ID
    const char* label;            // 界面标签（英文，与 ui-controls.md 一致）
    ParamKind kind;
    double minValue;              // Float/Int/Bool 的范围；Choice 时为 0..numOptions-1
    double maxValue;
    double defaultValue;          // Float/Int/Bool 的默认值
    bool logarithmic;             // 仅 Float：对数映射
    const char* unit;             // ""、Hz、ms、%、dB、st、oct、cents、BPM
    const char* const* options;   // 仅 Choice；稳定选项键数组
    int numOptions;               // 仅 Choice
    int defaultOptionIndex;       // 仅 Choice
};

// 全部 78 个参数的规格表（顺序与 ParameterIDs.h 的 kParameterIds 一致）。
const std::vector<ParamSpec>& parameterSpecs();

// 常用选项键组（稳定键，预设 JSON 使用这些键而非显示名）。
extern const char* const kVoiceModeOptions[3];
extern const char* const kOscWaveOptions[5];
extern const char* const kNoiseTypeOptions[2];
extern const char* const kEnvTriggerOptions[2];
extern const char* const kLfoShapeOptions[3];
extern const char* const kSyncDivisionOptions[6];
extern const char* const kDestinationOptions[12];
extern const char* const kFx1ModeOptions[4];

} // namespace subnext::params
