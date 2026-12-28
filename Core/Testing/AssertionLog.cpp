module JuceKit.Core;

namespace JuceKit
{

AssertionLog::AssertionLog()
{
    juce::Logger::setCurrentLogger(this);
}

AssertionLog::~AssertionLog()
{
    const int failures = failureCount.load();

    juce::Logger::setCurrentLogger(nullptr);

    if (failures > 0) {
        juce::Logger::outputDebugString(juce::String(failures) + " JUCE assertion(s) failed, so this test program fails.");

        std::fflush(nullptr);
        std::_Exit(failedExitCode);
    }
}

void AssertionLog::logMessage(const juce::String& message)
{
    if (message.startsWith(assertionPrefix)) {
        ++failureCount;
    }

    juce::Logger::outputDebugString(message);
}

}
