export module JuceKit.Core:CommandFifo;

import "JuceKit/JuceProcessor.h";
import "JuceKit/TrustedNonblocking.h";
import std;

/*
    CommandFifo transfers commands in the order they were added. One thread writes and one reads.
    When the reader falls behind, an audio callback cannot wait for space without risking a break
    in playback. A full queue keeps the earlier commands and rejects the incoming one. push
    returns false to the writer, and takeDroppedCount tells the reader how many it missed since
    its last check.
*/

export namespace JuceKit
{

template <typename Command, int Capacity = 512>
class CommandFifo
{
public:

    static_assert(Capacity > 0);

    bool push(const Command& command) noexcept [[clang::nonblocking]]
    {
        TRUSTED_NONBLOCKING(const juce::AbstractFifo::ScopedWrite scope = fifo.write(1));

        if (scope.blockSize1 == 0) {
            droppedCount.fetch_add(1);

            return false;
        }

        buffer[static_cast<std::size_t>(scope.startIndex1)] = command;

        return true;
    }

    template <std::invocable<const Command&> ApplyCommand>
    void drain(ApplyCommand&& apply)
    {
        const juce::AbstractFifo::ScopedRead scope = fifo.read(fifo.getNumReady());

        scope.forEach([this, &apply](int readIndex) {
            const std::size_t index = static_cast<std::size_t>(readIndex);

            apply(buffer[index]);
        });
    }

    [[nodiscard]] bool hasPending() const noexcept { return fifo.getNumReady() > 0; }

    int takeDroppedCount() noexcept { return droppedCount.exchange(0); }

    static constexpr int capacity = Capacity;

private:

    static constexpr int storedCount = Capacity + 1;

    juce::AbstractFifo fifo { storedCount };

    std::array<Command, storedCount> buffer {};

    std::atomic<int> droppedCount { 0 };
};

}
