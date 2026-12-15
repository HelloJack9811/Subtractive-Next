# JUCE 接入：默认使用随工作区分发的 GPLv3 JUCE 7.0.15-security。
# 可用缓存变量 SUBNEXT_JUCE_DIR 指向另一份 GPLv3 JUCE 7 源码树。
# 禁止指向 MinSynth 的 JUCE 9（AGPLv3）。

set(_subnext_default_juce_dir "${CMAKE_CURRENT_LIST_DIR}/../third_party/JUCE/7.0.15-security")

set(SUBNEXT_JUCE_DIR "${_subnext_default_juce_dir}"
    CACHE PATH
    "Path to a GPLv3 JUCE 7.0.15-security source tree")

if(NOT EXISTS "${SUBNEXT_JUCE_DIR}/CMakeLists.txt")
    message(FATAL_ERROR
        "JUCE was not found at '${SUBNEXT_JUCE_DIR}'. "
        "Set SUBNEXT_JUCE_DIR to a GPLv3 JUCE 7.0.15-security source tree, "
        "for example -DSUBNEXT_JUCE_DIR=E:/path/to/JUCE/7.0.15-security")
endif()

message(STATUS "SubNext: using JUCE at ${SUBNEXT_JUCE_DIR}")
add_subdirectory("${SUBNEXT_JUCE_DIR}" "${CMAKE_BINARY_DIR}/JUCE")
