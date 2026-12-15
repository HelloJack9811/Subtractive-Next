// 确定性测试运行器（JUCE UnitTest 控制台版，零第三方测试库）。
// 用法：subnext_tests [可再接 JUCE 的过滤参数，M0 未用]

#include <juce_core/juce_core.h>

#include <iostream>

namespace {

class ConsoleTestLogger : public juce::Logger
{
public:
    void logMessage(const juce::String& message) override
    {
        std::cout << message << std::endl;
    }
};

} // namespace

int main(int argc, char** argv)
{
    juce::ignoreUnused(argc, argv);

    ConsoleTestLogger logger;
    juce::Logger::setCurrentLogger(&logger);

    juce::UnitTestRunner runner;
    runner.setPassesAreLogged(false);
    runner.runAllTests();

    int failures = 0;
    for (int i = 0; i < runner.getNumResults(); ++i)
        if (auto* result = runner.getResult(i))
            failures += result->failures;

    juce::Logger::setCurrentLogger(nullptr);

    std::cout << (failures == 0 ? "ALL TESTS PASSED" : "TESTS FAILED")
              << " (failures: " << failures << ")" << std::endl;
    return failures == 0 ? 0 : 1;
}
