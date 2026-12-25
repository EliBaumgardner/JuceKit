export module JuceKit.Core:HostTestPort;

import "JuceKit/JuceProcessor.h";
import std;

/*
    HostTestPort lets a test program on the same computer inspect playback while a music
    application runs the plugin. The connection can also replace the plugin's saved settings.
    Release builds therefore require an explicit build option to open the port. listensInThisBuild
    tells a test whether a connection is available. The port opens only inside a music
    application the plugin recognises, so a standalone program stays closed; a test program that
    stands in for one asks for Listening::Always.
*/

export namespace JuceKit
{

class HostTestPort : private juce::InterprocessConnectionServer
{
public:
    struct Readings;

    enum class Listening { InKnownHost, Always };

    HostTestPort(juce::AudioProcessor& processor, const Readings& readings, const std::atomic<bool>& hostPlaying,
                 Listening listening = Listening::InKnownHost);
    ~HostTestPort() override;

    juce::var answer(const juce::var& request);

    struct Readings
    {
        void recordPrepare(double preparedSampleRate, int blockSize) noexcept
        {
            if constexpr (listensInThisBuild) {
                sampleRate       .store(preparedSampleRate);
                preparedBlockSize.store(blockSize);
            }
        }

        void recordBlock(int blockSize, double bpm) noexcept [[clang::nonblocking]]
        {
            if constexpr (listensInThisBuild) {
                lastBlockSize.store(blockSize);
                hostBpm      .store(bpm);

                blocksProcessed.fetch_add(1);
            }
        }

        std::atomic<double> sampleRate { 0.0 };
        std::atomic<double> hostBpm    { 0.0 };

        std::atomic<int> preparedBlockSize { 0 };
        std::atomic<int> lastBlockSize     { 0 };

        std::atomic<std::int64_t> blocksProcessed { 0 };
    };

    static_assert(std::atomic<double>::is_always_lock_free);
    static_assert(std::atomic<std::int64_t>::is_always_lock_free);

    static constexpr bool listensInThisBuild = JUCEKIT_HOST_TEST_PORT;

private:
    juce::InterprocessConnection* createConnectionObject() override;

    juce::var status    ();
    juce::var savedState();
    juce::var loadState (const juce::var& request);

    void writePortFile();

    static juce::var  refusal    (const juce::String& reason);
    static juce::File portsFolder();

    enum class Command
    {
        Status,
        GetState,
        SetState,
        Unknown
    };

    class Connection : public juce::InterprocessConnection
    {
    public:
        explicit Connection(HostTestPort& owner);
        ~Connection       () override;

        void connectionMade () override;
        void connectionLost () override;
        void messageReceived(const juce::MemoryBlock& message) override;

    private:
        HostTestPort& owner;
    };

    juce::AudioProcessor& processor;

    const Readings& readings;

    const std::atomic<bool>& hostPlaying;

    juce::CriticalSection connectionsLock;

    std::vector<std::unique_ptr<Connection>> connections;

    juce::File portFile;

    static std::atomic<int> instancesStarted;

    static constexpr int anyFreePort = 0;

    static constexpr const char* loopbackAddress = "127.0.0.1";
};

}
