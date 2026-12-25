export module JuceKit.Core:FrameClock;

import "JuceKit/JuceInterface.h";
import std;

/*
    FrameClock gives the animations on a canvas a common time for each display refresh. A node and
    its attached arrows can then advance together. The clock stops requesting frames when the last
    animation unsubscribes.
*/

export namespace KitUI
{

class FrameClock
{
public:

    class Subscription
    {
    public:

        Subscription() = default;
        ~Subscription();

        Subscription(const Subscription&)            = delete;
        Subscription& operator=(const Subscription&) = delete;

        void start(FrameClock* frameClock, std::function<void(double)> onFrame);
        void stop ();

        bool isActive() const;

    private:

        juce::WeakReference<FrameClock> owner;

        int subscriptionId = 0;
    };

    explicit FrameClock(juce::Component& host);

    int  subscribe  (std::function<void(double)> onFrame);
    void unsubscribe(int subscriptionId);

private:

    struct Entry
    {
        int id;

        std::function<void(double)> onFrame;
    };

    void advance(double frameSec);

    juce::Component& host;

    std::vector<Entry> entries;
    std::vector<Entry> dueEntries;

    int nextId = 1;

    bool advancing = false;

    juce::VBlankAttachment frames;

    JUCE_DECLARE_WEAK_REFERENCEABLE(FrameClock)
};

}
