module JuceKit.Core;

import "JuceKit/JuceProcessor.h";
import "JuceKit/NativeWindows.h";

namespace JuceKit
{

bool MessageLoop::pumpUntil(const std::function<bool()>& done, int timeoutMs)
{
    constexpr int sliceMs = 5;

    const juce::uint32 deadline = juce::Time::getMillisecondCounter() + static_cast<juce::uint32>(timeoutMs);

    while (! done() && juce::Time::getMillisecondCounter() < deadline) {
#if JUCE_MAC
        constexpr double sliceSeconds = sliceMs / 1000.0;

        NativeWindows::runEventLoop(sliceSeconds);
#else
        juce::Thread::sleep(sliceMs);
#endif

        juce::Timer::callPendingTimersSynchronously();
    }

    return done();
}

}
