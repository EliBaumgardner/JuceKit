export module JuceKit.Core:AssertionLog;

import "JuceKit/JuceProcessor.h";
import std;

/*
    AssertionLog makes a test program fail when JUCE reports a failed assertion, which by itself
    only prints a line and lets the test pass. JUCE hands the line to a logger only in a program
    built with JUCE_LOG_ASSERTIONS=1; without it the log sees nothing and no test fails. JUCE
    reports the objects a test leaked after main has returned, so the test main keeps one log
    that outlives it, and the log ends the program with an error when it is destroyed.
*/

export namespace JuceKit
{

class AssertionLog : public juce::Logger
{
public:

    AssertionLog();
    ~AssertionLog() override;

    void logMessage(const juce::String& message) override;

    static constexpr const char* assertionPrefix = "JUCE Assertion failure";

    static constexpr int failedExitCode = 1;

    std::atomic<int> failureCount { 0 };
};

}
