export module JuceKit.Core:MessageLoop;

import "JuceKit/JuceProcessor.h";
import std;

/*
    MessageLoop::pumpUntil lets a test wait for a condition without preventing JUCE timers from
    running on the same thread. It calls pending timers between short waits. On macOS those waits
    also run the native event loop. Other platforms sleep between timer checks, so a test there
    cannot rely on this helper to deliver ordinary window messages.
*/

export namespace JuceKit::MessageLoop
{

inline constexpr int defaultTimeoutMs = 30000;

bool pumpUntil(const std::function<bool()>& done, int timeoutMs = defaultTimeoutMs);

}
