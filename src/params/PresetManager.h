#pragma once
// 预设文件管理（架构 4.4，J2）：用户预设目录（默认 Documents\SubNext\Presets）、
// 保存 / 加载 / 上一个 / 下一个（按文件名排序循环）。不含工厂音色库。

#include <functional>

#include <juce_audio_processors/juce_audio_processors.h>

namespace subnext::params {

class PresetManager
{
public:
    // onStateLoaded：状态被替换后回调（消息线程；处理器用它同步 FX1 模式抑制标志）。
    explicit PresetManager(juce::AudioProcessorValueTreeState& apvts,
                           std::function<void()> onStateLoaded = {},
                           juce::File directoryOverride = {});

    juce::File directory() const;
    juce::String currentName() const { return currentName_; }
    void setCurrentName(const juce::String& name) { currentName_ = name; }

    static juce::String fileExtension() { return ".subnext"; }

    juce::StringArray presetNames() const; // 文件主干名，按名称排序
    bool saveAs(const juce::String& name);
    bool loadFromFile(const juce::File& file);
    bool loadByName(const juce::String& name);
    void next();
    void previous();

private:
    bool applyFile(const juce::File& file, const juce::String& name);

    juce::AudioProcessorValueTreeState& apvts_;
    std::function<void()> onStateLoaded_;
    juce::File directory_;
    juce::String currentName_ = "Init";
};

} // namespace subnext::params
