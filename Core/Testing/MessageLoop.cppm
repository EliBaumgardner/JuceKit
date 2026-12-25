export module JuceKit.Core:MessageLoop;

import "JuceKit/JuceProcessor.h";
import std;

/*
    MessageLoop lets a test wait for a result that depends on JUCE timers running on the same
    thread. It services pending timers until the condition holds or time runs out. On macOS it also
    runs the native event loop. Elsewhere, ordinary window messages may still be waiting when the
    test resumes.
*/

export namespace JuceKit::MessageLoop
{

inline constexpr int defaultTimeoutMs = 30000;

bool pumpUntil(const std::function<bool()>& done, int timeoutMs = defaultTimeoutMs);

}
