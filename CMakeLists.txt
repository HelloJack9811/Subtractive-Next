cmake_minimum_required(VERSION 3.22)

project(SubNext VERSION 1.2.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set_property(GLOBAL PROPERTY USE_FOLDERS YES)

if(MSVC)
    # 源码为 UTF-8；本机默认代码页是 936，需显式声明，否则中文注释与字符串会乱码。
    add_compile_options(/utf-8)
endif()

include(cmake/JUCE.cmake)

# ---------------------------------------------------------------------------
# subnext_dsp：纯 C++ DSP 层（不依赖 JUCE）。M0 仅含公共数值工具。
# ---------------------------------------------------------------------------
add_library(subnext_dsp STATIC
    src/dsp/DspCommon.cpp
    src/dsp/DspTypes.cpp
    src/dsp/Oscillator.cpp
    src/dsp/Noise.cpp
    src/dsp/SvfFilter.cpp
    src/dsp/Adsr.cpp
    src/dsp/Lfo.cpp
    src/dsp/Chorus.cpp
    src/dsp/Ensemble.cpp
    src/dsp/Phaser.cpp)
target_include_directories(subnext_dsp PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

# ---------------------------------------------------------------------------
# subnext_engine：引擎层（Voice / VoiceManager / 调制 / 全局总线）。
# M0 仅含 EngineTypes（枚举与稳定选项键）。
# ---------------------------------------------------------------------------
add_library(subnext_engine STATIC
    src/engine/EngineTypes.cpp
    src/engine/ModDestinations.cpp
    src/engine/Voice.cpp
    src/engine/VoiceManager.cpp
    src/engine/Fx1Processor.cpp
    src/engine/Fx2Processor.cpp
    src/engine/SynthEngine.cpp)
target_include_directories(subnext_engine PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(subnext_engine PUBLIC
    subnext_dsp
    juce::juce_core
    juce::juce_audio_basics
    juce::juce_data_structures)

# ---------------------------------------------------------------------------
# subnext_params：参数 ID、规格表草案（完整 APVTS 布局在 M5 接入）。
# ---------------------------------------------------------------------------
add_library(subnext_params STATIC
    src/params/ParameterSpecs.cpp
    src/params/ParameterLayout.cpp
    src/params/ParameterReader.cpp
    src/params/PresetSerializer.cpp
    src/params/PresetManager.cpp)
target_include_directories(subnext_params PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(subnext_params PUBLIC
    subnext_engine
    juce::juce_audio_processors
    juce::juce_data_structures)

# ---------------------------------------------------------------------------
# SubNext：Standalone 目标（v1.0 只出 Standalone；VST3 在 v1.0 验收后加入 FORMATS）。
# ---------------------------------------------------------------------------
juce_add_plugin(SubNext
    COMPANY_NAME "MinSynth"
    PRODUCT_NAME "SubNext"
    BUNDLE_ID "com.minsynth.subnext"
    PLUGIN_MANUFACTURER_CODE Mnsy
    PLUGIN_CODE Subn
    FORMATS Standalone
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(SubNext PRIVATE
    src/plugin/PluginProcessor.cpp
    src/plugin/SubNextAudioProcessor.cpp
    src/plugin/SubNextAudioProcessorEditor.cpp)

target_include_directories(SubNext PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_definitions(SubNext PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(SubNext PRIVATE
    subnext_params
    juce::juce_audio_utils
    juce::juce_gui_extra
    juce::juce_recommended_config_flags)

# ---------------------------------------------------------------------------
# subnext_tests：JUCE UnitTest 控制台运行器（零第三方测试库）。
# ---------------------------------------------------------------------------
add_executable(subnext_tests
    tests/TestMain.cpp
    tests/SkeletonTests.cpp
    tests/OscillatorTests.cpp
    tests/NoiseTests.cpp
    tests/EnvelopeTests.cpp
    tests/FilterTests.cpp
    tests/LfoTests.cpp
    tests/ModulationTests.cpp
    tests/VoiceManagerTests.cpp
    tests/EffectsTests.cpp
    tests/ParameterLayoutTests.cpp
    tests/SerializationTests.cpp)
target_include_directories(subnext_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(subnext_tests PRIVATE
    subnext_params
    juce::juce_core
    juce::juce_recommended_config_flags)

# ---------------------------------------------------------------------------
# subnext_render：无 GUI 离线渲染工具（M0 空壳；渲染用例自 M1 起补充）。
# ---------------------------------------------------------------------------
add_executable(subnext_render
    tools/render/OfflineRenderMain.cpp)
target_include_directories(subnext_render PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(subnext_render PRIVATE
    subnext_params
    juce::juce_core
    juce::juce_recommended_config_flags)
