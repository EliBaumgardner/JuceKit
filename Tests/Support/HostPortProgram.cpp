import "JuceKit/JuceProcessor.h";
import JuceKit.Core;
import std;

class ProbeProcessor : public juce::AudioProcessor
{
public:
    const juce::String getName() const override { return "HostPortProbe"; }

    void prepareToPlay   (double, int) override {}
    void releaseResources() override {}
    void processBlock    (juce::AudioBuffer<float>&, juce::MidiBuffer&) override {}

    double getTailLengthSeconds() const override { return 0.0; }

    bool acceptsMidi () const override { return false; }
    bool producesMidi() const override { return false; }
    bool hasEditor   () const override { return false; }

    juce::AudioProcessorEditor* createEditor() override { return nullptr; }

    int getNumPrograms   () override { return 1; }
    int getCurrentProgram() override { return 0; }

    void setCurrentProgram(int) override {}
    void changeProgramName(int, const juce::String&) override {}

    const juce::String getProgramName(int) override { return {}; }

    void getStateInformation(juce::MemoryBlock& destination) override
    {
        destination = state;
    }

    void setStateInformation(const void* data, int sizeInBytes) override
    {
        const std::size_t stateSize = static_cast<std::size_t>(sizeInBytes);

        state.replaceAll(data, stateSize);
    }

    juce::MemoryBlock state;
};

static constexpr double probeSampleRate = 48000.0;
static constexpr double probeBpm        = 120.0;

static constexpr int probeBlockSize = 256;
static constexpr int longestRunMs   = 60000;

int main()
{
    const juce::ScopedJuceInitialiser_GUI juceInitialiser;

    const std::atomic<bool> hostPlaying { true };

    std::atomic<bool> inputClosed { false };

    ProbeProcessor processor;

    JuceKit::HostTestPort::Readings readings;

    std::thread inputWatcher([&inputClosed] {
        while (std::cin.get() != std::char_traits<char>::eof()) {
        }

        inputClosed.store(true);
    });

    readings.recordPrepare(probeSampleRate, probeBlockSize);
    readings.recordBlock  (probeBlockSize, probeBpm);

    const JuceKit::HostTestPort port(processor, readings, hostPlaying, JuceKit::HostTestPort::Listening::Always);

    inputWatcher.detach();

    JuceKit::MessageLoop::pumpUntil([&inputClosed] { return inputClosed.load(); }, longestRunMs);

    return 0;
}
